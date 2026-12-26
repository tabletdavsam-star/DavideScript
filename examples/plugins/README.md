# Esempi plugin DavideScript

Ogni plugin è codice DavideScript. Per un plugin distribuito come cartella, il motore cerca il file entry point `main.ScriptD`.

## HelloWorld

`HelloWorld/main.ScriptD` definisce la funzione `saluta(nome)`. Lo script `../usa_plugin.ScriptD` carica la cartella e usa la funzione.

## Regole essenziali

- Carica i plugin con `usa_plugin "percorso"` all'inizio del programma.
- Puoi caricare al massimo cinque plugin per esecuzione.
- Puoi indicare una cartella o un file `.ScriptD`.
- Le funzioni dichiarate nel plugin diventano disponibili al chiamante.
- I plugin eseguono codice: usa soltanto plugin fidati.

Un plugin ScriptD può aggiungere funzioni, ma non può modificare la grammatica o aggiungere nuove keyword al parser.
