#!/bin/sh
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s <dump-root-containing-system>\n' "$0" >&2
    exit 2
fi

device_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec "$device_dir/setup-makefiles.sh" "$1"
