#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PREFIX=${PREFIX:-"$HOME/.local"}
BIN_DIR="$PREFIX/bin"
DATA_DIR="$PREFIX/share/davidescript"
DOC_DIR="$PREFIX/share/doc/davidescript"

if [ ! -x "$ROOT/bin/DavideScript" ]; then
    echo "Pacchetto non valido: manca bin/DavideScript." >&2
    exit 1
fi

mkdir -p "$BIN_DIR" "$DATA_DIR" "$DOC_DIR"
install -m 755 "$ROOT/bin/DavideScript" "$BIN_DIR/DavideScript"
[ ! -d "$ROOT/examples" ] || cp -R "$ROOT/examples" "$DATA_DIR/"
for file in README.md CHANGELOG.md VERSION.txt Dizionario_DavideScript_3.0.0.md; do
    [ ! -f "$ROOT/$file" ] || install -m 644 "$ROOT/$file" "$DOC_DIR/$file"
done

printf '\nDavideScript installato in %s\n' "$BIN_DIR/DavideScript"
case ":$PATH:" in
    *":$BIN_DIR:"*) ;;
    *) printf 'Aggiungi %s al PATH per avviarlo da qualsiasi cartella.\n' "$BIN_DIR" ;;
esac
printf 'Avvio: %s/DavideScript --version\n' "$BIN_DIR"
