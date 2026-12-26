# Changelog DavideScript

## [3.0.0] — Sviluppo

### Motore
- Aggiornamento dell'identità e della versione del motore a 3.0.0.
- Gestione dell'esecuzione CLI: il processo termina al termine dello script invece di rimanere bloccato su Windows.
- Contesto dei plugin isolato per ogni esecuzione.
- Controlli su percorsi mancanti, plugin duplicati e caricamenti ricorsivi.

### Plugin
- Nuova istruzione `usa_plugin "percorso"`.
- Caricamento da un file `.ScriptD` o da una cartella contenente `main.ScriptD`.
- Massimo cinque plugin per esecuzione.
- Le funzioni dichiarate dai plugin sono disponibili nello stesso ambiente dello script principale.
- Percorsi relativi risolti rispetto allo script o al plugin che li carica.

### Installer e distribuzione
- Installer allineato alla versione 3.0.0.
- Installer autonomo con motore e icona incorporati nelle risorse Windows.\n- Verifica SHA-256 del motore incorporato prima dell'installazione.
- Opzione per aggiungere la cartella di installazione al PATH utente.
- Pipeline Windows per motore, installer e pacchetto portatile.
- Workflow di pubblicazione release con checksum.

### Strumenti e documentazione
- Aggiornati gli script di compilazione Windows e Linux.
- Aggiornate le istruzioni d'uso e la documentazione plugin.
- Aggiunti esempi e test automatici per il limite di cinque plugin.

## [2.1.0]
Versione precedente: motore nativo C++17, libreria standard ampliata, gestione avanzata del flusso e importazione di moduli.


## [3.0.0] - Chiusura temporizzata della console

- Aggiunta `chiudi_quando tempo` per avviare il timer dall'inizio dello script.
- Aggiunti `mostrabile_risultato mostra` e `chiudi_quando risultato` per avviare il timer quando viene generato un risultato mostrabile corrispondente.
- Senza l'istruzione, la console Windows rimane aperta fino alla chiusura manuale.
- Aggiornati launcher Windows, associazione dei file `.ScriptD`, README e dizionario ufficiale.
- Aggiunti test automatici per il comportamento temporizzato e per l'assenza della direttiva.
