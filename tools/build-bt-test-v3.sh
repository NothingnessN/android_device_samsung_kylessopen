#!/usr/bin/env bash
# v3 uses the existing readonly-source Docker build and updated v3 packager.
# No device toggle, flash or reboot. Run this script manually on the host.
set -euo pipefail
task_tools=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
exec bash "$task_tools/build-bt-test-v2.sh"
