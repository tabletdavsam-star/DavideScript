# Plugin Godot per DavideScript

Il plugin espone le funzioni godot_avvia, godot_connesso, godot_invia, godot_ricevi e godot_chiudi.

Il trasporto usa TCP su loopback (127.0.0.1) e messaggi testuali delimitati da newline. Il server accetta una connessione alla volta. Il plugin deve essere caricato all'inizio dello script con usa_plugin.

Le primitive TCP sono integrate nel motore DavideScript 3.0. Il file main.ScriptD fornisce l'API di alto livello.

## Sicurezza e limiti

- Il server ascolta esclusivamente su 127.0.0.1, non sulla rete locale.
- Porta predefinita dell'esempio: 4242.
- Una riga equivale a un messaggio; non inserire newline dentro un singolo messaggio.
- godot_ricevi() restituisce vuoto se non è ancora arrivato un messaggio completo.
- Questa prima versione gestisce un client Godot per processo DavideScript.
