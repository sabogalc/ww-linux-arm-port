#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Optional public-release step, inside the SAME Debian ARM64 build image.
# Downloads source packages only; does not upgrade installed build libraries.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
[[ $(id -u) == 0 ]] || { echo 'Run inside the root build container, not with sudo on the host.' >&2; exit 2; }
[[ -f /etc/debian_version ]] || { echo 'This collector requires the documented Debian image.' >&2; exit 2; }
source_package=$(dpkg-query -W -f='${source:Package}' libzstd-dev)
source_version=$(dpkg-query -W -f='${source:Version}' libzstd-dev)
[[ -n "$source_package" && -n "$source_version" ]] || exit 2
printf '%s\n' \
  'deb-src http://archive.debian.org/debian bullseye main' \
  'deb-src http://archive.debian.org/debian-security bullseye-security main' \
  > /etc/apt/sources.list.d/ww-release-sources.list
apt-get -o Acquire::Check-Valid-Until=false update
out="$root/dependency-sources/zstd"
mkdir -p "$out"
cd "$out"
apt-get -o Acquire::Check-Valid-Until=false --download-only source "$source_package=$source_version"
printf '%s=%s\n' "$source_package" "$source_version" > SOURCE-PACKAGE.txt
sha256sum ./*.dsc ./*.tar.* > SHA256SUMS
cd "$root"
python3 tools/source_archive.py dist/ww-portmaster-r2.2-source.zip
printf 'Source archive refreshed with exact zstd source inputs. Publish it with its matching binary and manifests.\n'
