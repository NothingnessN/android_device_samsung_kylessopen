#!/usr/bin/env python3
"""Repack the captured legacy boot image, preserving every other ramdisk entry.

All binary inputs/outputs belong below --artifacts. This never accesses a device.
"""
import argparse
import gzip
import hashlib
import json
import struct
from pathlib import Path


def sha(data):
    return hashlib.sha256(data).hexdigest()


def align(value, page=4):
    return (value + page - 1) // page * page


def unpack(image):
    assert image[:8] == b'ANDROID!'
    h = struct.unpack_from('<10I', image, 8)
    ks, ka, rs, ra, ss, sa, tags, page, dt, unused = h
    assert not ss and not dt and not unused, 'Only legacy v0 without second/DT supported'
    ramoff = page + align(ks, page)
    end = ramoff + align(rs, page)
    return h, image[page:page+ks], gzip.decompress(image[ramoff:ramoff+rs]), end


def entries(data):
    result = []
    pos = 0
    while True:
        assert data[pos:pos+6] == b'070701', 'Expected newc archive'
        fields = [int(data[pos+6+i*8:pos+14+i*8], 16) for i in range(13)]
        ns, size = fields[11], fields[6]
        name = data[pos+110:pos+110+ns-1].decode()
        start = align(pos+110+ns)
        end = align(start+size)
        result.append((name, fields, data[start:start+size], data[pos:end]))
        pos = end
        if name == 'TRAILER!!!':
            assert not any(data[pos:])
            return result


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--artifacts', type=Path, required=True)
    ap.add_argument('--device-init', type=Path, required=True)
    args = ap.parse_args()
    root = args.artifacts.resolve()
    assert root.is_relative_to(Path.home() / 'kylessopen-artifacts')
    original = (root/'boot-device-original-partition.img').read_bytes()
    out = (root/'boot-out-original.img').read_bytes()
    h, kernel, archive, image_end = unpack(original)
    oh, ok, oa, oe = unpack(out)
    assert h == oh and kernel == ok and archive == oa
    assert original[:len(out)] == out, 'out image differs from installed image prefix'
    assert not any(original[len(out):]), 'Unexpected partition trailer; review required'
    old = entries(archive)
    target = next(e for e in old if e[0] == 'init.qcom.rc')
    source = args.device_init.read_bytes()
    marker = b'\n# Legacy android_usb MTP/PTP modes.'
    assert source.count(marker) == 1
    addition = marker + source.split(marker)[1]
    assert b'on property:sys.usb.config=mtp' not in target[2]
    assert target[2] == source.split(marker)[0], 'Installed init differs from source baseline'
    chunks = []
    for name, fields, data, raw in old:
        if name == 'init.qcom.rc':
            data += addition
            fields = fields.copy()
            fields[6] = len(data)
            header = b'070701'+b''.join(f'{v:08x}'.encode() for v in fields)
            raw = header+name.encode()+b'\0'
            raw += b'\0' * (align(len(raw))-len(raw))
            raw += data
            raw += b'\0' * (align(len(raw))-len(raw))
        chunks.append(raw)
    new_archive = b''.join(chunks)
    new_archive += b'\0'*(align(len(new_archive), 512)-len(new_archive))
    compressed = gzip.compress(new_archive, mtime=0)
    page = h[7]
    header = bytearray(original[:page])
    struct.pack_into('<I', header, 16, len(compressed))
    digest = hashlib.sha1()
    for data in (kernel, compressed, b''):
        digest.update(data)
        digest.update(struct.pack('<I', len(data)))
    header[576:608] = digest.digest()+b'\0'*12
    repacked = bytes(header)+kernel+b'\0'*(align(len(kernel),page)-len(kernel))
    repacked += compressed+b'\0'*(align(len(compressed),page)-len(compressed))
    assert len(repacked) <= len(original)
    repacked += b'\0'*(len(original)-len(repacked))
    nh, nk, na, ne = unpack(repacked)
    assert nk == kernel
    assert all(a == b for i, (a,b) in enumerate(zip(h,nh)) if i != 2)
    assert all(a == b for i,(a,b) in enumerate(zip(original[:page],repacked[:page]))
               if not (16 <= i < 20 or 576 <= i < 608))
    after = entries(na)
    assert [e[0] for e in old] == [e[0] for e in after]
    changed = [a[0] for a,b in zip(old,after) if a[3] != b[3]]
    assert changed == ['init.qcom.rc']
    for a,b in zip(old,after):
        if a[0] == 'init.qcom.rc':
            assert all(x == y for i,(x,y) in enumerate(zip(a[1],b[1])) if i != 6)
            assert b[2] == a[2]+addition
    (root/'boot-usb-ramdisk-only.img').write_bytes(repacked)
    (root/'kernel-original.zImage').write_bytes(kernel)
    (root/'kernel-repacked.zImage').write_bytes(nk)
    for label, contents in [('original',old),('repacked',after)]:
        listing = [{'name':n,'newc_metadata':f,'sha256':sha(d)} for n,f,d,r in contents]
        (root/'evidence'/f'ramdisk-{label}-manifest.json').write_text(json.dumps(listing,indent=2)+'\n')
        for n,f,d,r in contents:
            if n in ('init.qcom.rc','init.usb.rc'):
                (root/'evidence'/f'{label}-{n}').write_bytes(d)
    report = {'boot_block':'/dev/block/mmcblk0p8', 'partition_bytes':len(original),
              'device_partition_sha256':sha(original), 'out_sha256':sha(out),
              'out_is_exact_device_prefix':True, 'remaining_device_bytes_all_zero':True,
              'original_header_words':list(h), 'new_header_words':list(nh),
              'base_hex':hex(h[1]-0x8000), 'kernel_offset_hex':'0x8000',
              'ramdisk_offset_hex':hex(h[3]-(h[1]-0x8000)),
              'second_offset_hex':hex(h[5]-(h[1]-0x8000)),
              'tags_offset_hex':hex(h[6]-(h[1]-0x8000)),
              'cmdline':original[64:576].split(b'\0')[0].decode(),
              'kernel_sha256':sha(kernel), 'changed_ramdisk_entries':changed,
              'ramdisk_entry_count':len(old), 'repacked_sha256':sha(repacked),
              'rollback_is_entire_original_device_partition':True}
    (root/'evidence'/'boot-verification.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))


if __name__ == '__main__':
    main()
