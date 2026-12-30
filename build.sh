#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
umask 077
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
for name in test test_bus test_reports; do
    cc -std=c11 -Wall -Werror "touch/$name.c" -o "$tmp/$name"
    "$tmp/$name"
done
bash touch/native/build.sh
if [[ ${1:-} == --legacy ]]; then bash touch/build.sh; fi
