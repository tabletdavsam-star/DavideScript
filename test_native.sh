#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
BIN="./DavideScript"
[ -x "$BIN" ] || { echo "Compila prima con ./build_linux.sh" >&2; exit 1; }

version="$($BIN --version)"
printf '%s\n' "$version" | grep -q '3.0.0'
echo "OK: versione CLI"

actual="$($BIN examples/primo_programma.ScriptD)"
expected='Ciao dal mondo DavideScript 3.0.0!
Il motore nativo C++17 è pronto.'
[ "$actual" = "$expected" ] || {
    echo "TEST FALLITO: esempio base"
    printf 'Atteso:\n%s\nRicevuto:\n%s\n' "$expected" "$actual"
    exit 1
}
echo "OK: esempio base"

actual="$($BIN examples/usa_plugin.ScriptD)"
[ "$actual" = "Ciao, Davide!" ] || {
    echo "TEST FALLITO: plugin HelloWorld"
    printf 'Ricevuto:\n%s\n' "$actual"
    exit 1
}
echo "OK: caricamento plugin da cartella"


TMP="$(mktemp -d)"
cat > "$TMP/godot-bridge.ScriptD" <<EOF
usa_plugin "$PWD/examples/plugins/Godot"
godot_avvia(4242)
mostra godot_chiudi()
EOF
[ "$("$BIN" "$TMP/godot-bridge.ScriptD")" = "vero" ] || {
    echo "TEST FALLITO: avvio e chiusura del server TCP Godot"
    exit 1
}
echo "OK: plugin Godot e server TCP"

# Test bidirectional TCP exchange with a local client, like the Godot connector.
GODOT_TEST_PORT="$(python3 - <<'PY'
import socket
with socket.socket() as s:
    s.bind(("127.0.0.1", 0))
    print(s.getsockname()[1])
PY
)"
cat > "$TMP/godot-e2e.ScriptD" <<EOF
usa_plugin "$PWD/examples/plugins/Godot"
godot_avvia($GODOT_TEST_PORT)
finche (non godot_connesso()) {
    attendi(10)
}
sia messaggio = vuoto
finche (messaggio == vuoto) {
    messaggio = godot_ricevi()
    attendi(5)
}
mostra messaggio
godot_invia("PONG_DA_DAVIDESCRIPT")
godot_chiudi()
EOF
python3 - "$BIN" "$TMP/godot-e2e.ScriptD" "$GODOT_TEST_PORT" <<'PY'
import socket
import subprocess
import sys
import time

binary, script, port = sys.argv[1], sys.argv[2], int(sys.argv[3])
process = subprocess.Popen([binary, script], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
client = None
try:
    deadline = time.monotonic() + 8
    while True:
        try:
            client = socket.create_connection(("127.0.0.1", port), timeout=1)
            break
        except OSError:
            if process.poll() is not None:
                output, error = process.communicate()
                raise RuntimeError("DavideScript è terminato prima della connessione. Output: %s Errore: %s" % (output, error))
            if time.monotonic() >= deadline:
                raise RuntimeError("Timeout: DavideScript non ha aperto il server TCP")
            time.sleep(0.05)
    client.sendall(b"PING_DA_GODOT\n")
    response = b""
    while b"\n" not in response:
        chunk = client.recv(1024)
        if not chunk:
            break
        response += chunk
    if response != b"PONG_DA_DAVIDESCRIPT\n":
        raise RuntimeError("Risposta TCP inattesa: %r" % response)
    output, error = process.communicate(timeout=5)
    if "PING_DA_GODOT" not in output:
        raise RuntimeError("DavideScript non ha ricevuto il messaggio: %s %s" % (output, error))
finally:
    if client is not None:
        client.close()
    if process.poll() is None:
        process.kill()
        process.wait()
print("OK: scambio TCP bidirezionale con client Godot")
PY

trap 'rm -rf "$TMP"' EXIT
for n in 1 2 3 4 5 6; do
    mkdir -p "$TMP/p$n"
    printf 'funzione plugin_%s() { ritorna %s }\n' "$n" "$n" > "$TMP/p$n/main.ScriptD"
done

cat > "$TMP/five.ScriptD" <<EOF
usa_plugin "$TMP/p1"
usa_plugin "$TMP/p2"
usa_plugin "$TMP/p3"
usa_plugin "$TMP/p4"
usa_plugin "$TMP/p5"
mostra plugin_5()
EOF
[ "$("$BIN" "$TMP/five.ScriptD")" = "5" ] || {
    echo "TEST FALLITO: caricamento di cinque plugin"
    exit 1
}
echo "OK: limite massimo consentito"

cat > "$TMP/six.ScriptD" <<EOF
usa_plugin "$TMP/p1"
usa_plugin "$TMP/p2"
usa_plugin "$TMP/p3"
usa_plugin "$TMP/p4"
usa_plugin "$TMP/p5"
usa_plugin "$TMP/p6"
EOF
if "$BIN" "$TMP/six.ScriptD" >"$TMP/six.out" 2>"$TMP/six.err"; then
    echo "TEST FALLITO: il sesto plugin doveva essere rifiutato"
    exit 1
fi
grep -q 'limite massimo di 5 plugin' "$TMP/six.err"
echo "OK: rifiuto del sesto plugin"

cat > "$TMP/late.ScriptD" <<EOF
mostra "prima"
usa_plugin "$TMP/p1"
EOF
if "$BIN" "$TMP/late.ScriptD" >"$TMP/late.out" 2>"$TMP/late.err"; then
    echo "TEST FALLITO: usa_plugin tardivo doveva essere rifiutato"
    exit 1
fi
grep -q "usa_plugin deve comparire all'inizio" "$TMP/late.err"
echo "OK: posizione iniziale obbligatoria"

cat > "$TMP/duplicate.ScriptD" <<EOF
usa_plugin "$TMP/p1"
usa_plugin "$TMP/p1"
EOF
if "$BIN" "$TMP/duplicate.ScriptD" >"$TMP/duplicate.out" 2>"$TMP/duplicate.err"; then
    echo "TEST FALLITO: plugin duplicato doveva essere rifiutato"
    exit 1
fi
grep -q 'plugin già caricato' "$TMP/duplicate.err"
echo "OK: rifiuto plugin duplicato"

cat > "$TMP/direct.ScriptD" <<EOF
funzione diretta() { ritorna "file" }
EOF
cat > "$TMP/direct-main.ScriptD" <<EOF
usa_plugin "$TMP/direct.ScriptD"
mostra diretta()
EOF
[ "$("$BIN" "$TMP/direct-main.ScriptD")" = "file" ]
echo "OK: caricamento plugin da file singolo"

mkdir -p "$TMP/nested1" "$TMP/nested2"
cat > "$TMP/nested2/main.ScriptD" <<EOF
funzione seconda() { ritorna 2 }
EOF
cat > "$TMP/nested1/main.ScriptD" <<EOF
usa_plugin "../nested2"
funzione prima() { ritorna 1 }
EOF
cat > "$TMP/nested-main.ScriptD" <<EOF
usa_plugin "$TMP/nested1"
mostra prima() + seconda()
EOF
[ "$("$BIN" "$TMP/nested-main.ScriptD")" = "3" ]
echo "OK: caricamento plugin annidato"

mkdir -p "$TMP/recursive"
cat > "$TMP/recursive/main.ScriptD" <<EOF
usa_plugin "."
EOF
cat > "$TMP/recursive-main.ScriptD" <<EOF
usa_plugin "$TMP/recursive"
EOF
if "$BIN" "$TMP/recursive-main.ScriptD" >"$TMP/recursive.out" 2>"$TMP/recursive.err"; then
    echo "TEST FALLITO: caricamento ricorsivo doveva essere rifiutato"
    exit 1
fi
grep -q 'caricamento ricorsivo del plugin' "$TMP/recursive.err"
echo "OK: rifiuto caricamento ricorsivo"

echo "Tutti i test DavideScript 3.0.0 sono superati."


# Chiusura temporizzata dall'avvio: il codice 86 è il segnale del launcher Windows.
cat > "$TMP/close-when.ScriptD" <<'EOF'
chiudi_quando tempo "0.05"
mostra "timer attivo"
EOF
set +e
"$BIN" "$TMP/close-when.ScriptD" >"$TMP/close-when.out" 2>"$TMP/close-when.err"
close_status=$?
set -e
[ "$close_status" -eq 86 ] || {
    echo "TEST FALLITO: chiudi_quando tempo doveva restituire il segnale 86 (ricevuto $close_status)"
    cat "$TMP/close-when.err"
    exit 1
}
[ "$(cat "$TMP/close-when.out")" = "timer attivo" ]
echo "OK: chiudi_quando tempo"

# Chiusura attivata da un risultato mostrabile.
cat > "$TMP/close-result.ScriptD" <<'EOF'
mostrabile_risultato mostra "Questo script si chiuderà tra 0.05 secondi"
chiudi_quando risultato "0.05"
EOF
set +e
"$BIN" "$TMP/close-result.ScriptD" >"$TMP/close-result.out" 2>"$TMP/close-result.err"
result_status=$?
set -e
[ "$result_status" -eq 86 ] || {
    echo "TEST FALLITO: chiudi_quando risultato doveva restituire 86 (ricevuto $result_status)"
    cat "$TMP/close-result.err"
    exit 1
}
[ "$(cat "$TMP/close-result.out")" = "Questo script si chiuderà tra 0.05 secondi" ]
echo "OK: risultato mostrabile avvia il timer"

cat > "$TMP/no-close-when.ScriptD" <<'EOF'
mostra "console persistente"
EOF
"$BIN" "$TMP/no-close-when.ScriptD" >"$TMP/no-close-when.out"
[ "$?" -eq 0 ]
[ "$(cat "$TMP/no-close-when.out")" = "console persistente" ]
echo "OK: senza chiudi_quando il motore termina normalmente e il launcher mantiene aperta la console"
