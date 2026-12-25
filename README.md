# DavideScript 1.0.0 — Native engine

DavideScript is an Italian-keyword programming language with a native C++17 engine.
The engine does not require Python at runtime.

## Build on GitHub (no local compiler needed)

Upload the contents of this folder to the root of your GitHub repository. Then open
**Actions → DavideScript - Build Windows → Run workflow**. The workflow compiles
`DavideScript.exe` on a GitHub-hosted Windows runner and publishes it as the
`DavideScript-Windows-x64` artifact.

The workflow compiles `davidescript.cpp` directly; it does not depend on
`build_windows.bat`.

## Run

```cmd
DavideScript.exe examples\primo_programma.ScriptD
```

## Important scope of this build

This version is a native interpreter/runtime for `.ScriptD` source files.
It does **not yet** compile each `.ScriptD` program into a standalone Windows
`.exe`, and it does not yet include the one-file installer or automatic updater.
Those are subsequent development milestones.

# DavideScript 1.0 — Native Engine (sviluppo)

DavideScript è un linguaggio di programmazione con sintassi originale in italiano. Questa versione di sviluppo introduce il primo **motore nativo proprietario**: lexer, parser, runtime, gestione degli ambienti e funzioni integrate sono implementati nel progetto DavideScript in C++17.

## Importante

- Il motore **non usa Python** e non richiede Python sul PC dove viene eseguito.
- Il codice sorgente resta nei file `.ScriptD`.
- Il motore legge ed esegue direttamente `.ScriptD`.
- In questa fase non viene generato bytecode `.dsbc`: abbiamo rimosso quel formato dalla strada principale.
- Il file Windows `DavideScript.exe` viene prodotto compilando `davidescript.cpp` con il compilatore C++ di Windows. Lo ZIP contiene il sorgente e gli script di build; non contiene ancora un `.exe` Windows precompilato.

## Compilazione su Windows

1. Installa **Visual Studio Build Tools** con il componente *Desktop development with C++* (oppure MinGW-w64).
2. Estrai lo ZIP.
3. Apri `build_windows.bat` con doppio clic, oppure da un terminale.
4. Il programma generato sarà `DavideScript.exe` nella cartella principale.

Non serve Python, pip o alcuna libreria esterna.

## Compilazione su Linux

```bash
chmod +x build_linux.sh
./build_linux.sh
./DavideScript examples/primo_programma.ScriptD
```

Richiede un compilatore C++17 (ad esempio GCC o Clang).

## Esecuzione

```text
DavideScript.exe programma.ScriptD
DavideScript.exe --versione
```

## Esempio

```text
sia nome = "Davide"
mostra "Ciao, " + nome

funzione quadrato(n) {
    ritorna n * n
}

mostra quadrato(7)
```

## Sintassi attualmente implementata

- Variabili: `sia nome = valore`
- Costanti: `costante PI = 3.14`
- Output: `mostra espressione`
- Condizioni: `se (condizione) { ... } altrimenti { ... }`
- Cicli: `finche (condizione) { ... }`, `per elemento in lista { ... }`
- Funzioni: `funzione nome(parametri) { ... }`, `ritorna valore`
- Controllo cicli: `rompi`, `continua`
- Valori: numeri, stringhe, booleani (`vero`/`falso`), `vuoto`, liste
- Operatori: `+ - * / %`, confronti, `e`, `o`, `non`
- Assegnazioni composte: `+=`, `-=`, `*=`, `/=`
- Commenti: `#` oppure `//`
- Indici di liste e stringhe, anche negativi

## Funzioni integrate

`lunghezza(x)`, `testo(x)`, `numero(x)`, `intervallo(fine)` o `intervallo(inizio, fine)`, `tipo(x)`, `aggiungi(lista, valore)`, `contiene(contenitore, valore)`, `massimo(lista)`, `minimo(lista)`, `assoluto(x)`, `arrotonda(x[, cifre])`, `radice(x)`.

## Estensioni

- Sorgente: **`.ScriptD`**
- Bytecode: non previsto in questa fase.

## Stato

Questa è una build di sviluppo per arrivare a DavideScript 1.0. Non è ancora la release finale: installer `.exe`, aggiornamento dal repository e test completi su Windows saranno completati nelle fasi successive.
