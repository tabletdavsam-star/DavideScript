# DavideScript 3.0.0

### Il tuo linguaggio. Le tue possibilità.

DavideScript è un linguaggio di programmazione indipendente con motore nativo C++17 e file sorgente `.ScriptD`.

## Motore 3.0.0

- Interprete nativo C++17.
- Sistema di plugin caricabili direttamente dagli script.
- Fino a **5 plugin per script**.
- I plugin possono aggiungere funzioni e procedure all'ambiente dello script.
- Importazione di moduli e risoluzione dei percorsi rispetto allo script/plugin chiamante.

## Utilizzare un plugin

Un plugin può essere indicato come percorso di una cartella contenente `main.ScriptD`, oppure direttamente come percorso del file `.ScriptD`.

Esempio di struttura:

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

Nel programma principale, i plugin devono essere caricati all'inizio, prima di qualsiasi altra istruzione:

```text
usa_plugin "C:\Users\Davide\Downloads\HelloWorld"

saluta("Davide")
```

È possibile ripetere `usa_plugin` fino a cinque volte. Il motore segnala un errore se il percorso non esiste, il plugin è già stato caricato, il caricamento è ricorsivo oppure si supera il limite. I plugin eseguono codice: carica soltanto plugin di cui ti fidi.

## Requisiti di sviluppo

- Windows o Linux.
- Compilatore compatibile con C++17.
- Sorgenti e strumenti di compilazione del progetto.

## Sviluppo

DavideScript è un progetto indipendente sviluppato da **PriorBench**.

---

**DavideScript — Semplice da imparare. Potente da utilizzare.**
