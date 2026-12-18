#!/usr/bin/env python3
"""Read-only, bounded host monitoring; never clears logs or changes device state."""
import argparse
import hashlib
import json
import subprocess
import time
from datetime import datetime, timezone
from pathlib import Path


def adb(*args):
    p = subprocess.run(['adb', *args], capture_output=True, timeout=45)
    return p.returncode, p.stdout, p.stderr


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--output', type=Path, required=True)
    ap.add_argument('--minutes', type=float, default=60)
    ap.add_argument('--interval', type=float, default=60)
    args = ap.parse_args()
    root = args.output.expanduser().resolve()
    if not root.is_relative_to(Path.home()/'kylessopen-artifacts'):
        ap.error('Output must be below ~/kylessopen-artifacts')
    if args.minutes < 0 or args.interval < 10:
        ap.error('Require minutes >= 0, interval >= 10 seconds')
    root.mkdir(parents=True, exist_ok=True)
    log = (root/'logcat-stream.txt').open('ab')
    err = (root/'logcat-stream-errors.txt').open('ab')
    stream = subprocess.Popen(['adb','logcat','-b','all','-v','threadtime'], stdout=log, stderr=err)
    seen = set()
    index = root/'observations.jsonl'
    end = time.monotonic()+args.minutes*60
    try:
        while True:
            stamp = datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ')
            folder = root/stamp
            folder.mkdir(exist_ok=True)
            status, lib, error = adb('exec-out','cat','/system/lib/libgui.so')
            record = {'utc':stamp,'libgui_read_status':status,
                      'libgui_sha256':hashlib.sha256(lib).hexdigest() if status==0 else None,
                      'stream_running':stream.poll() is None, 'new_tombstones':[]}
            for tag in ('system_app_crash','system_app_native_crash','system_server_crash'):
                code, data, error = adb('shell','dumpsys','dropbox','--print',tag)
                (folder/(tag+'.txt')).write_bytes(data+error)
            code, listing, error = adb('shell','ls /data/tombstones/tombstone_[0-9][0-9] 2>/dev/null')
            for name in listing.decode(errors='replace').split():
                if not name.startswith('/data/tombstones/tombstone_'):
                    continue
                code, data, error = adb('exec-out','cat',name)
                digest = hashlib.sha256(data).hexdigest()
                if code==0 and digest not in seen:
                    seen.add(digest)
                    filename = Path(name).name+'-'+digest[:12]+'.txt'
                    (folder/filename).write_bytes(data)
                    record['new_tombstones'].append(filename)
            code, data, error = adb('shell','cat /proc/uptime; pidof system_server com.android.settings; getprop sys.boot_completed')
            (folder/'state.txt').write_bytes(data+error)
            with index.open('a') as f:
                f.write(json.dumps(record)+'\n')
            if time.monotonic() >= end:
                break
            time.sleep(min(args.interval, max(0,end-time.monotonic())))
    finally:
        stream.terminate()
        try:
            stream.wait(timeout=5)
        except subprocess.TimeoutExpired:
            stream.kill()
            stream.wait()
        log.close()
        err.close()


if __name__ == '__main__':
    main()
