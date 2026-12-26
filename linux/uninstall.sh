#!/usr/bin/env sh
set -eu

PREFIX=${PREFIX:-"$HOME/.local"}
BIN="$PREFIX/bin/DavideScript"
DATA="$PREFIX/share/davidescript"
DOC="$PREFIX/share/doc/davidescript"

rm -f "$BIN"
rm -rf "$DATA" "$DOC"
printf 'DavideScript rimosso da %s\n' "$PREFIX"
