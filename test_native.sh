#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
BIN="./DavideScript"
[ -x "$BIN" ] || { echo "Compila prima con ./build_linux.sh"; exit 1; }
check() {
  file="$1"; expected="$2"; actual="$($BIN "$file")"
  if [ "$actual" != "$expected" ]; then
    echo "TEST FALLITO: $file"; echo "Atteso:"; printf '%s\n' "$expected"; echo "Ricevuto:"; printf '%s\n' "$actual"; exit 1
  fi
  echo "OK: $file"
}
check tests/funzioni_e_ricorsione.ScriptD "120"
check tests/liste_e_cicli.ScriptD "10
4
1
4"
check tests/short_circuit.ScriptD "falso
vero"
check examples/primo_programma.ScriptD "Ciao dal mondo DavideScript 1.0!
Benvenuto, Davide
7 al quadrato = 49"
check examples/controllo_flusso.ScriptD "Colore: rosso
Colore: verde
Colore: blu
Somma da 1 a 5: 15
La lista contiene verde? vero"
echo "Tutti i test nativi sono superati."
