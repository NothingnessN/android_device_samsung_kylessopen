#!/usr/bin/env python3
# Make a legacy ARM ET_EXEC Android executable acceptable to CM13's bionic.
#
# The binaries are linked with a PT_PHDR program header whose p_vaddr
# (0x8034) and every internal address (dynamic pointers, relocations, symbol
# values, entry point) are expressed in the same 0x8000-based virtual address
# space.  bionic derives load_bias from PT_PHDR, so simply flipping e_type to
# ET_DYN is enough; NOTHING else may be rebased, otherwise the dynamic section
# and relocations point outside the loaded image.
import struct
import sys

EH = struct.Struct('<16sHHIIIIIHHHHHH')

def convert(path):
    with open(path, 'rb') as f:
        data = bytearray(f.read())
    if data[:4] != b'\x7fELF' or data[4] != 1 or data[5] != 1:
        raise SystemExit('%s: not a 32-bit little-endian ELF' % path)
    eh = list(EH.unpack_from(data, 0))
    if eh[1] == 3:
        print('%s: already ET_DYN' % path)
        return
    if eh[1] != 2:
        raise SystemExit('%s: unexpected e_type %d' % (path, eh[1]))
    eh[1] = 3  # ET_DYN
    EH.pack_into(data, 0, *eh)
    with open(path, 'wb') as f:
        f.write(data)
    print('%s: ET_EXEC -> ET_DYN' % path)

if __name__ == '__main__':
    for path in sys.argv[1:]:
        convert(path)
