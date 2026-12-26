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
