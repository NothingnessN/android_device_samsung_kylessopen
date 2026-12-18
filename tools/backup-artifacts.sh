#!/usr/bin/env bash
# Archive the persistent artifact and evidence roots after each important ZIP.
# The archive and its checksum stay outside Git under ~/kylessopen-artifacts.
set -euo pipefail

artifact_root=${KYLESSOPEN_ARTIFACTS:-$HOME/kylessopen-artifacts}
evidence_root=${KY_EVIDENCE_ROOT:-$HOME/ky-evidence}
[ -d "$artifact_root" ] || { echo "ERROR: missing artifact root: $artifact_root" >&2; exit 1; }
[ -d "$evidence_root" ] || { echo "ERROR: missing evidence root: $evidence_root" >&2; exit 1; }
archive_dir="$artifact_root/archives"
mkdir -p "$archive_dir"
stamp=$(date -u +%Y%m%dT%H%M%SZ)
archive="$archive_dir/kylessopen-artifacts-and-evidence-$stamp.tar.gz"
manifest="$archive.sha256"

tar -czf "$archive" --exclude='kylessopen-artifacts/archives/*' \
  -C "$HOME" kylessopen-artifacts ky-evidence
sha256sum "$archive" > "$manifest"
printf 'Created %s\n' "$archive"
cat "$manifest"
