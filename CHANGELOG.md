# Changelog DavideScript

## 1.0.0-dev1 — Native Engine
- Introdotto `davidescript.cpp`: primo lexer, parser e runtime nativo proprietario.
- Rimosso il runtime Python dal pacchetto di sviluppo.
- Rimosso l'installer Python e la dipendenza da Python.
- Esecuzione diretta dei sorgenti `.ScriptD`.
- Mantenute le parole chiave e le funzionalità principali del linguaggio.
- Aggiunti test nativi per ricorsione, funzioni, liste, cicli e short-circuit.
- Aggiunti script di compilazione Windows e Linux.
- Aggiunta GitHub Actions per produrre l'eseguibile Windows quando il progetto sarà nel repository.
- Il bytecode `.dsbc` non viene generato in questa build.

Questa è una build di sviluppo, non ancora la release finale 1.0.0.
