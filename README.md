# DavideScript 3.0.0

### Il tuo linguaggio. Le tue possibilità.

DavideScript è un linguaggio di programmazione indipendente con interprete nativo **C++17** e file sorgente **`.ScriptD`**.

La serie 3.0 introduce il caricamento dei plugin direttamente dal programma, una CLI che termina correttamente dopo l'esecuzione e una distribuzione Windows con installer verificato tramite SHA-256.

## Novità 3.0

- Motore nativo C++17.
- Sistema plugin tramite `usa_plugin`.
- Fino a **5 plugin per ogni esecuzione**.
- Funzioni dichiarate dai plugin disponibili nello script che li carica.
- Percorsi relativi risolti rispetto allo script/plugin chiamante.
- Controlli per plugin mancanti, duplicati, ricorsivi e file con estensione errata.
- CLI con `--version` e `--help`.
- Installer Windows con associazione `.ScriptD`, collegamento Start e opzione PATH.
- Verifica SHA-256 del motore prima dell'installazione.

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

## Avvio rapido

### Windows

1. Compila con Visual Studio Build Tools e C++ oppure MinGW-w64:
   `build_windows.bat`
2. Esegui:
   `DavideScript.exe percorso\programma.ScriptD`

### Linux

1. Compila:
   `./build_linux.sh`
2. Esegui:
   `./DavideScript percorso/programma.ScriptD`

### Comandi CLI

- `DavideScript --version` — mostra la versione del motore.
- `DavideScript --help` — mostra l'aiuto.
- `DavideScript programma.ScriptD` — esegue uno script.

## Installer Windows

La pipeline Windows genera un installer autonomo e un pacchetto portatile. Il setup include un manifest UAC `requireAdministrator`: Windows mostra la normale richiesta di autorizzazione amministratore prima di avviare le modifiche di installazione. Il setup non si nasconde, non si auto-avvia all'accesso, non scarica componenti in background e non disattiva protezioni di Windows. La pipeline di release genera:

- `DavideScript-Setup.exe` — installer guidato.
- `DavideScript.exe` — motore autonomo.
- `DavideScript-3.0.0-Windows-x64.zip` — pacchetto portatile con esempi e documentazione.
- `SHA256SUMS.txt` — checksum dei file distribuiti.

L'installer incorpora direttamente il motore e l'icona, quindi non deve scaricare file durante l'installazione. Prima di copiare il motore, verifica il suo hash SHA-256. Non disinstalla automaticamente le versioni precedenti: rimuovi manualmente la vecchia cartella prima di installare una nuova versione, come previsto dal flusso di aggiornamento del progetto.

## Compilazione dai sorgenti

- Compilatore C++17.
- Windows: MSVC o MinGW-w64.
- Linux: GCC o Clang.

Script disponibili: `build_windows.bat`, `build_linux.sh`, `run_windows.bat`, `run_linux.sh`. È disponibile anche `CMakeLists.txt` per generare una build con CMake.

## Test automatici

Dopo aver compilato il motore su Linux o in un ambiente POSIX, esegui `sh test_native.sh` per verificare CLI, esempi, caricamento plugin, limite massimo, ordine e duplicati. Le pipeline GitHub Actions verificano il motore con GCC, Clang e MSVC.

## Documentazione

- [Dizionario DavideScript 3.0.0](Dizionario_DavideScript_3.0.0.md)
- [Changelog](CHANGELOG.md)
- [Esempi](examples/)

DavideScript è un progetto indipendente sviluppato da **PriorBench**.

---

**DavideScript — Semplice da imparare. Potente da utilizzare.**
