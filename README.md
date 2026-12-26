# DavideScript 3.0.0

### Il tuo linguaggio. Le tue possibilità.

DavideScript è un linguaggio di programmazione indipendente con interprete nativo **C++17** e file sorgente **`.ScriptD`**.

La serie 3.0 introduce il caricamento dei plugin direttamente dal programma, una CLI multipiattaforma e pacchetti di distribuzione per Windows e Linux.

## Novità 3.0

- Motore nativo C++17.
- Sistema plugin tramite `usa_plugin`.
- Chiusura temporizzata opzionale della console Windows tramite `chiudi_quando tempo "secondi"`; senza questa istruzione la finestra resta aperta fino alla chiusura manuale.
- Fino a **5 plugin per ogni esecuzione**.
- Funzioni dichiarate dai plugin disponibili nello script che li carica.
- Percorsi relativi risolti rispetto allo script/plugin chiamante.
- Controlli per plugin mancanti, duplicati, ricorsivi e file con estensione errata.
- CLI con `--version` e `--help`.
- Windows: installer guidato con UAC, associazione `.ScriptD`, collegamento Start e opzione PATH.
- Linux x86_64: pacchetto Debian `.deb` e archivio portatile `.tar.gz`.
- Verifica SHA-256 dei pacchetti Linux e del motore nell'installer Windows.

## Plugin

Un plugin è un file `.ScriptD` oppure una cartella che contiene un file chiamato `main.ScriptD`.

Struttura:

```text
HelloWorld/
└── main.ScriptD
```

Contenuto di `HelloWorld/main.ScriptD`:

```text
funzione saluta(nome) {
    mostra "Ciao, " + nome + "!"
}
```

Caricamento nel programma principale:

```text
usa_plugin "C:\Users\Davide\Downloads\HelloWorld"

saluta("Davide")
```

Puoi caricare più plugin, fino a cinque:

```text
usa_plugin "plugins/Matematica"
usa_plugin "plugins/Testo"
usa_plugin "plugins/Grafica"
```

Le istruzioni `usa_plugin` devono stare all'inizio del file, prima delle altre istruzioni. Il caricamento esegue il codice del plugin nell'ambiente del programma: installa o carica soltanto plugin provenienti da fonti fidate. I plugin possono aggiungere funzioni richiamabili, ma non introducono nuove parole chiave o modificano la grammatica del linguaggio.

Vedi [gli esempi plugin](examples/plugins/README.md) e [l'esempio completo](examples/usa_plugin.ScriptD).

## Integrazione Godot (prima versione)

DavideScript può aprire un server TCP locale e accettare la connessione di Godot 4. Il plugin si carica in DavideScript con `usa_plugin`; nel progetto Godot si aggiunge il client `examples/godot/GodotConnector.gd`. La comunicazione usa `127.0.0.1:4242` e messaggi UTF-8 separati da newline. Il server ascolta soltanto sul computer locale.

Vedi [guida Godot](examples/godot/README.md) e [plugin Godot](examples/plugins/Godot/README.md).

## Avvio rapido

### Windows

1. Compila con Visual Studio Build Tools e C++ oppure MinGW-w64: `build_windows.bat`.
2. Esegui: `DavideScript.exe percorso\programma.ScriptD`.

### Linux

Per compilare dai sorgenti:

```sh
./build_linux.sh
./DavideScript percorso/programma.ScriptD
```

Per installare il pacchetto Debian scaricato dalle GitHub Actions:

```sh
sudo apt install ./DavideScript-3.0.0-linux-amd64.deb
```

Per usare la versione portable, estrai `DavideScript-3.0.0-linux-x86_64.tar.gz` ed esegui `./bin/DavideScript`. Facoltativamente, `./install.sh` installa nella cartella utente `~/.local` senza privilegi amministrativi. Per rimuoverla usa `./uninstall.sh` con lo stesso utente e prefisso.

I pacchetti Linux pubblicati da questa pipeline sono destinati a **Linux x86_64**. Per ARM64 o altre architetture, compila dai sorgenti.

### Chiusura della console Windows

Per impostazione predefinita, al termine dello script la console resta aperta finché non viene chiusa manualmente. La chiusura automatica è facoltativa e usa una sola delle due modalità:

**Timer dall'avvio**
```text
chiudi_quando tempo "30"
```
Il conto alla rovescia parte dall'avvio del motore.

**Timer attivato da un risultato mostrabile**
```text
mostrabile_risultato mostra "Questo script si chiuderà tra 10 secondi"
chiudi_quando risultato "10"
```
`mostrabile_risultato mostra` visualizza il messaggio e registra il testo come risultato. `chiudi_quando risultato "10"` attende un risultato mostrabile che contenga `10`; quando lo trova, avvia un conto alla rovescia di 10 secondi. Il risultato può essere generato prima o dopo la direttiva `chiudi_quando`, purché lo script sia ancora in esecuzione.

Il valore del timer deve essere compreso tra 0 e 31.536.000 secondi. Senza `chiudi_quando`, la finestra non si chiude automaticamente.

### Comandi CLI

- `DavideScript --version` — mostra la versione del motore.
- `DavideScript --help` — mostra l'aiuto.
- `DavideScript programma.ScriptD` — esegue uno script.

## Distribuzione Windows

La pipeline Windows genera un installer autonomo e un pacchetto portatile. Il setup include un manifest UAC `requireAdministrator`: Windows mostra la normale richiesta di autorizzazione amministratore prima di avviare le modifiche di installazione. Il setup non si nasconde, non si auto-avvia all'accesso, non scarica componenti in background e non disattiva protezioni di Windows. La pipeline genera:

- `DavideScript-Setup.exe` — installer guidato.
- `DavideScript.exe` — motore autonomo.
- `DavideScript-3.0.0-Windows-x64.zip` — pacchetto portatile con esempi e documentazione.
- `SHA256SUMS.txt` — checksum dei file distribuiti.

L'installer incorpora direttamente il motore e l'icona, quindi non deve scaricare file durante l'installazione. Prima di copiare il motore, verifica il suo hash SHA-256. Non disinstalla automaticamente le versioni precedenti: rimuovi manualmente la vecchia cartella prima di installare una nuova versione.

## Distribuzione Linux

La pipeline `DavideScript 3.0 - Linux Packages` compila e testa il motore, quindi crea:

- `DavideScript-3.0.0-linux-amd64.deb` — pacchetto Debian/Ubuntu x86_64.
- `DavideScript-3.0.0-linux-x86_64.tar.gz` — distribuzione portatile con motore, esempi e script di installazione/rimozione.
- `SHA256SUMS-linux.txt` — checksum SHA-256 dei pacchetti.

Per dettagli, vedere [la guida Linux](linux/README.md).

## Compilazione dai sorgenti

- Compilatore C++17.
- Windows: MSVC o MinGW-w64.
- Linux: GCC o Clang.

Sono disponibili `build_windows.bat`, `build_linux.sh`, `run_windows.bat`, `run_linux.sh` e `CMakeLists.txt`.

## Test automatici

Dopo aver compilato il motore su Linux o in un ambiente POSIX, esegui `sh test_native.sh` per verificare CLI, esempi, caricamento plugin, limite massimo, ordine e duplicati. Le pipeline GitHub Actions verificano il motore con GCC, Clang e MSVC e generano i pacchetti Linux e Windows.

## Documentazione

- [Dizionario DavideScript 3.0.0](Dizionario_DavideScript_3.0.0.md)
- [Changelog](CHANGELOG.md)
- [Esempi](examples/)
- [Guida Linux](linux/README.md)

DavideScript è un progetto indipendente sviluppato da **PriorBench**.

---

**DavideScript — Semplice da imparare. Potente da utilizzare.**
