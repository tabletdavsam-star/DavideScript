#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ ! -x "$ROOT/DavideScript" ]; then
    echo "DavideScript non compilato. Esegui prima ./build_linux.sh" >&2
    exit 1
fi
if [ "$#" -eq 0 ]; then
    exec "$ROOT/DavideScript"
fi
exec "$ROOT/DavideScript" "$@"
