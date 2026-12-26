# Dizionario ufficiale — DavideScript 3.0.0

> Riferimento: branch `V3.0.0`, sorgente `davidescript.cpp`.
> Questo documento descrive le aggiunte e le differenze introdotte dalla versione 3.0.0. Le funzioni standard ereditate dalla 2.1.0 restano disponibili; per il catalogo storico delle funzioni native consulta `Dizionario_DavideScript_2.1.0.md`.

## 1. Nuova istruzione: `usa_plugin`

**Sintassi**

```text
usa_plugin "percorso"
```

Carica un plugin nel contesto di esecuzione dello script.

Il percorso può indicare:
- Una cartella contenente `main.ScriptD`.
- Direttamente un file con estensione `.ScriptD`.

**Esempio**

```text
usa_plugin "plugins/HelloWorld"

saluta("Davide")
```

Il plugin può dichiarare funzioni con la normale sintassi del linguaggio. Le funzioni diventano disponibili nello stesso ambiente dello script chiamante.

**Regole**

- Le istruzioni `usa_plugin` devono essere collocate prima delle altre istruzioni del file.
- Massimo 5 plugin per esecuzione, inclusi quelli caricati da altri plugin.
- Lo stesso percorso canonico non può essere caricato due volte.
- I caricamenti ricorsivi vengono rifiutati.
- Un file plugin deve avere estensione `.ScriptD`.
- Un percorso inesistente o privo di `main.ScriptD` produce un errore.
- I percorsi relativi sono risolti rispetto al file che esegue il caricamento.

> **Sicurezza:** il codice di un plugin viene eseguito nel processo e nell'ambiente dello script. Carica soltanto plugin di cui ti fidi.

I plugin aggiungono funzioni richiamabili, non nuove parole chiave, operatori o regole grammaticali.

## 2. CLI

| Comando | Descrizione |
|---|---|
| `DavideScript programma.ScriptD` | Esegue un programma |
| `DavideScript --version` | Mostra la versione |
| `DavideScript --help` | Mostra l'aiuto |

Al termine dello script il processo termina e restituisce il codice di uscita.

## 3. Costanti globali

- `PI` — costante numerica π.
- `E` — costante numerica di Nepero.
- `VER` — stringa `"3.0.0"`.

## 4. Libreria standard ereditata

Le funzioni native già presenti nella 2.1.0 restano parte del linguaggio 3.0.0. Il catalogo dettagliato delle funzioni ereditate è mantenuto in `Dizionario_DavideScript_2.1.0.md`; le firme vanno considerate riferite al motore 2.1.0 fino alla verifica puntuale di ogni funzione sul sorgente 3.0.0.

## 5. Formato dei plugin

Plugin in cartella:

```text
NomePlugin/
└── main.ScriptD
```

Plugin in file singolo:

```text
NomePlugin.ScriptD
```

Non è richiesto un installer separato, una DLL o la modifica dell'eseguibile: il plugin è caricato dal motore già installato.


## 6. Chiusura automatica: `chiudi_quando`

L'istruzione `chiudi_quando` configura una sola modalità di chiusura automatica per esecuzione. Le parole chiave e le modalità sono tutte minuscole.

### Modalità `tempo`

```text
chiudi_quando tempo "30"
```

Il conto alla rovescia parte dall'avvio del motore, anche se l'istruzione viene incontrata più avanti nel file. Il valore può essere un numero, un testo numerico oppure un'espressione/variabile che restituisce un numero.

### Modalità `risultato`

```text
mostrabile_risultato mostra "Questo script si chiuderà tra 10 secondi"
chiudi_quando risultato "10"
```

- `mostrabile_risultato mostra` è un comando distinto da `mostra`: visualizza il testo e registra quel testo come risultato mostrabile.
- `chiudi_quando risultato "10"` attende un risultato mostrabile che contenga il testo `10`.
- Quando viene trovato il risultato, parte un conto alla rovescia di 10 secondi.
- Il risultato può essere generato prima o dopo `chiudi_quando risultato`, mentre lo script è ancora in esecuzione.
- Se il risultato non viene mai generato, il motore resta in attesa; `chiudi()` conserva il comportamento di terminazione immediata.

### Regole comuni

- Intervallo consentito: da 0 a 31.536.000 secondi.
- `chiudi_quando` può essere dichiarato una sola volta per esecuzione.
- Alla scadenza, il motore restituisce il codice 86, riservato al launcher Windows per chiudere la console.
- Senza `chiudi_quando`, la finestra della console Windows resta aperta dopo la fine dello script finché l'utente non la chiude manualmente.
- `mostra` non cambia comportamento e resta indipendente da `mostrabile_risultato`.

**Esempio: timer dall'avvio**

```text
chiudi_quando tempo "30"
mostra "La finestra si chiuderà 30 secondi dopo l'avvio."
```

**Esempio: timer attivato da un risultato**

```text
mostrabile_risultato mostra "Questo script si chiuderà tra 10 secondi"
chiudi_quando risultato "10"
```
