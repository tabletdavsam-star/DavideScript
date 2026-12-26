# Dizionario ufficiale — DavideScript 3.0.0

> Riferimento: branch `V3.0.0`, file `davidescript.cpp`.
> Questo documento distingue le 287 registrazioni esplicite dalle 700 funzioni generate da famiglie numerate.
> Le descrizioni sono sintetiche; la firma esatta e i vincoli vanno letti insieme all'implementazione della versione indicata.

## Conteggio

| Gruppo | Quantità |
|---|---:|
| Funzioni registrate esplicitamente | 287 |
| Funzioni generate automaticamente | 700 |
| **Totale** | **987** |

## Convenzioni

- `nome(...)` indica una chiamata di funzione.
- `valore` indica un argomento generico; gli argomenti facoltativi sono indicati tra parentesi quadre quando la firma è confermata dal sorgente.
- Molte funzioni convertono gli argomenti in numeri o testi secondo le regole interne dell'interprete.
- Gli esempi sono da verificare contro il motore 3.0.0 prima della pubblicazione come tutorial.

## 1. Istruzioni e funzionalità della versione 3.0.0

### Caricamento dei plugin: `usa_plugin`

**Sintassi**

```text
usa_plugin "percorso"
```

Carica un plugin nel contesto di esecuzione dello script.

Il percorso può indicare:
- Una cartella contenente il file `main.ScriptD`.
- Direttamente un file con estensione `.ScriptD`.

**Esempio**

```text
usa_plugin "plugins/HelloWorld"

saluta("Davide")
```

Le funzioni dichiarate dal plugin diventano disponibili nello stesso ambiente dello script che lo carica.

**Regole**
- Le istruzioni `usa_plugin` devono essere collocate prima delle altre istruzioni del file.
- È consentito caricare al massimo 5 plugin per esecuzione, inclusi quelli caricati da altri plugin.
- Lo stesso percorso canonico non può essere caricato due volte.
- I caricamenti ricorsivi vengono rifiutati.
- Un file plugin deve avere estensione `.ScriptD`.
- Una cartella plugin deve contenere `main.ScriptD`.
- I percorsi relativi sono risolti rispetto al file che esegue il caricamento.
- I plugin aggiungono funzioni richiamabili, non nuove parole chiave, operatori o regole grammaticali.

**Sicurezza:** il codice di un plugin viene eseguito nel processo e nell'ambiente dello script. Carica soltanto plugin di cui ti fidi.

### Chiusura automatica: `chiudi_quando`

Configura una sola modalità di chiusura automatica per ogni esecuzione. Le modalità disponibili sono `tempo` e `risultato`.

**Modalità tempo**

```text
chiudi_quando tempo "30"
```

Avvia un conto alla rovescia di 30 secondi. Il conteggio parte dall'avvio del motore, anche se l'istruzione viene incontrata più avanti nel file.

**Modalità risultato**

```text
mostrabile_risultato mostra "Questo script si chiuderà tra 10 secondi"
chiudi_quando risultato "10"
```

Attende un risultato mostrabile che contenga il testo indicato. Quando viene trovato, parte il conto alla rovescia specificato.

Il risultato può essere generato prima o dopo `chiudi_quando risultato`, mentre lo script è ancora in esecuzione. Se non viene mai generato, il motore resta in attesa.

**Regole**
- Il tempo deve essere compreso tra 0 e 31.536.000 secondi.
- Il valore può essere un numero, un testo numerico oppure un'espressione o variabile che restituisce un numero.
- `chiudi_quando` può essere dichiarato una sola volta per esecuzione.
- Alla scadenza, il motore restituisce il codice di uscita 86.
- Senza `chiudi_quando`, la console Windows resta aperta dopo la fine dello script finché l'utente non la chiude manualmente.
- `chiudi()` conserva il comportamento di terminazione immediata.

### Risultato mostrabile: `mostrabile_risultato mostra`

**Sintassi**

```text
mostrabile_risultato mostra "Testo da mostrare"
```

Visualizza il testo e, in aggiunta, lo registra come risultato mostrabile. È un comando distinto da `mostra`: il comando `mostra` normale non registra risultati e mantiene il proprio comportamento.

### Comandi da terminale

| Comando | Descrizione |
|---|---|
| `DavideScript programma.ScriptD` | Esegue un programma |
| `DavideScript --version` | Mostra la versione |
| `DavideScript --help` | Mostra l'aiuto |

Al termine dello script il processo termina e restituisce il codice di uscita.

---

## 2. Funzioni integrate esplicite (287)

### Generali e conversioni

- **`lunghezza(...)`** — Restituisce la lunghezza di un testo o di una raccolta.
- **`testo(...)`** — Converte un valore in testo.
- **`numero(...)`** — Converte un valore in numero.
- **`tipo(...)`** — Restituisce il tipo del valore.
- **`intervallo(...)`** — Genera una sequenza numerica.
- **`aggiungi(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`rimuovi(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`contiene(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`massimo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`minimo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`assoluto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`arrotonda(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`radice(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`potenza(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`casuale(...)`** — Genera un valore casuale.
- **`leggi(...)`** — Legge un valore dall'input.
- **`attendi(...)`** — Sospende l'esecuzione per un intervallo.
- **`chiudi(...)`** — Termina lo script con il codice previsto dall'implementazione.

### Matematica e numeri

- **`pavimento(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`soffitto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`troncamento(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`seno(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`coseno(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`tangente(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`arcoseno(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`arcocoseno(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`arcotangente(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`logaritmo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`logaritmo10(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`esponenziale(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`gradi(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`radianti(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`media(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`somma(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`fattoriale(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`segno_numerico(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`pari(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`dispari(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`parte_intera(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`frazione(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`segno_calcolato(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`reciproco(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`quadrato(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`cubo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`doppio(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`triplo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`meta(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`negativo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`valore_minimo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`valore_massimo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`infinito(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`nan_numero(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`seno_iperbolico(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`coseno_iperbolico(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`tangente_iperbolica(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`arcoseno_iperbolico(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`arcocoseno_iperbolico(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`arcotangente_iperbolica(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`errore(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`errore_complementare(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`gamma(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`log_gamma(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`resto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`quoziente(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`distanza(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`interpola(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`percentuale(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`logaritmo2(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`logaritmo1piu(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`esponenziale_meno_uno(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`ipotenusa(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`angolo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`mantissa(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`decimale_positivo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`prodotto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`differenza(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`quoziente_reale(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`somma_due(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`media_due(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`media_geometrica(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`media_armonica(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`clamp_unitario(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`is_finito(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`is_nan(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`doppio_testo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`codifica_esadecimale(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`decodifica_esadecimale(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`lista_somma(...)`** — Opera su una lista: somma.
- **`lista_media(...)`** — Opera su una lista: media.
- **`lista_mediana(...)`** — Opera su una lista: mediana.
- **`lista_prodotto(...)`** — Opera su una lista: prodotto.
- **`lista_pari(...)`** — Opera su una lista: pari.
- **`lista_dispari(...)`** — Opera su una lista: dispari.
- **`lista_somma_cumulativa(...)`** — Opera su una lista: somma cumulativa.

### Testi

- **`maiuscolo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`minuscolo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`taglia(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`sostituisci(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`dividi(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`unisci(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`inverti(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`primo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`ultimo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`inizia_con_testo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`finisce_con_testo(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`conta_testo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`ripeti_stringa(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`sinistra(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`destra(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`sottotesto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`codice_carattere(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`carattere(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`inverti_maiuscole(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`riempi_sinistra(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`riempi_destra(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`unisci_liste(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`taglia_lista(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`unisci_percorso(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`conta_carattere(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`conta_parola(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`testo_ha_prefisso(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`testo_ha_suffisso(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`posizione(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`ultima_posizione(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`solo_numeri(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`solo_lettere(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`solo_spazi(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`e_vuoto(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`lunghezza_byte(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`ripeti_testo_n(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`senza_spazi(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`rimuovi_spazi(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`normalizza_spazi(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`prima_lettera(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`ultima_lettera(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`rimuovi_primo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`rimuovi_ultimo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`inserisci_testo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`sovrascrivi_testo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`contiene_maiuscole(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`contiene_minuscole(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`contiene_cifre(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`contiene_simboli(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`inverti_parole(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`conta_righe(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`conta_vocali(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`conta_consonanti(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`solo_ascii(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`maschera_testo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`rimuovi_cifre(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`rimuovi_lettere(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`rimuovi_punteggiatura(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`mantieni_cifre(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`mantieni_lettere(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`mantieni_ascii(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`sostituisci_primo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`sostituisci_ultimo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`taglia_inizio(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`taglia_fine(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`centra_testo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`ripeti_carattere(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`prefisso(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`suffisso(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`confronta_testo(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`uguale_senza_maiuscole(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`conteggio_sottotesto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`estrai_parole(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`carattere_iniziale(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`carattere_finale(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`primo_indice(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`ultimo_indice(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.

### Liste

- **`copia_lista(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`svuota_lista(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`inserisci_lista(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`indice_di(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`frequenza(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`prendi_casuale(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`lista_inversa(...)`** — Opera su una lista: inversa.
- **`lista_senza_primo(...)`** — Opera su una lista: senza primo.
- **`lista_senza_ultimo(...)`** — Opera su una lista: senza ultimo.
- **`lista_doppia(...)`** — Opera su una lista: doppia.
- **`lista_tripla(...)`** — Opera su una lista: tripla.
- **`lista_concatenata(...)`** — Opera su una lista: concatenata.
- **`lista_piattita(...)`** — Opera su una lista: piattita.
- **`lista_varianza(...)`** — Opera su una lista: varianza.
- **`lista_dev_standard(...)`** — Opera su una lista: dev standard.
- **`lista_minimo_indice(...)`** — Opera su una lista: minimo indice.
- **`lista_massimo_indice(...)`** — Opera su una lista: massimo indice.
- **`lista_positivi(...)`** — Opera su una lista: positivi.
- **`lista_negativi(...)`** — Opera su una lista: negativi.
- **`lista_zeri(...)`** — Opera su una lista: zeri.
- **`lista_testi(...)`** — Opera su una lista: testi.
- **`lista_numeri(...)`** — Opera su una lista: numeri.
- **`lista_booleani(...)`** — Opera su una lista: booleani.
- **`lista_senza_vuoti(...)`** — Opera su una lista: senza vuoti.
- **`lista_appiattisci_uno(...)`** — Opera su una lista: appiattisci uno.
- **`lista_prendi_primi(...)`** — Opera su una lista: prendi primi.
- **`lista_prendi_ultimi(...)`** — Opera su una lista: prendi ultimi.
- **`lista_taglia_fondo(...)`** — Opera su una lista: taglia fondo.
- **`lista_ruota_sinistra(...)`** — Opera su una lista: ruota sinistra.
- **`lista_ruota_destra(...)`** — Opera su una lista: ruota destra.
- **`lista_duplicati(...)`** — Opera su una lista: duplicati.
- **`lista_senza_duplicati(...)`** — Opera su una lista: senza duplicati.
- **`lista_frequenze(...)`** — Opera su una lista: frequenze.
- **`lista_zip(...)`** — Opera su una lista: zip.
- **`lista_indici(...)`** — Opera su una lista: indici.
- **`lista_valori_unici(...)`** — Opera su una lista: valori unici.
- **`lista_riempi(...)`** — Opera su una lista: riempi.
- **`lista_ripeti(...)`** — Opera su una lista: ripeti.
- **`lista_differenze(...)`** — Opera su una lista: differenze.
- **`lista_moltiplica(...)`** — Opera su una lista: moltiplica.
- **`lista_aggiungi_inizio(...)`** — Opera su una lista: aggiungi inizio.
- **`lista_aggiungi_fine(...)`** — Opera su una lista: aggiungi fine.
- **`lista_rimuovi_valore(...)`** — Opera su una lista: rimuovi valore.
- **`lista_sostituisci_indice(...)`** — Opera su una lista: sostituisci indice.
- **`lista_spezza(...)`** — Opera su una lista: spezza.
- **`lista_campiona(...)`** — Opera su una lista: campiona.
- **`lista_mescola(...)`** — Opera su una lista: mescola.
- **`lista_file(...)`** — Opera su una lista: file.
- **`lista_cartelle(...)`** — Opera su una lista: cartelle.

### File, cartelle e percorsi

- **`scrivi_file(...)`** — Scrive contenuto in un file.
- **`leggi_file(...)`** — Legge il contenuto di un file.
- **`esiste_file(...)`** — Verifica se un file esiste.
- **`dimensione_file(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`crea_cartella(...)`** — Crea una cartella.
- **`esiste_cartella(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`elimina_file(...)`** — Elimina un file.
- **`rinomina_file(...)`** — Rinomina un file.
- **`elenco_cartella(...)`** — Restituisce gli elementi di una cartella.
- **`percorso_assoluto(...)`** — Analizza o manipola un percorso: assoluto.
- **`percorso_nome(...)`** — Analizza o manipola un percorso: nome.
- **`percorso_estensione(...)`** — Analizza o manipola un percorso: estensione.
- **`percorso_parent(...)`** — Analizza o manipola un percorso: parent.
- **`percorso_stem(...)`** — Analizza o manipola un percorso: stem.
- **`percorso_relativo(...)`** — Analizza o manipola un percorso: relativo.
- **`percorso_normalizza(...)`** — Analizza o manipola un percorso: normalizza.
- **`percorso_esiste(...)`** — Analizza o manipola un percorso: esiste.
- **`percorso_is_file(...)`** — Analizza o manipola un percorso: is file.
- **`percorso_is_cartella(...)`** — Analizza o manipola un percorso: is cartella.
- **`percorso_vuoto(...)`** — Analizza o manipola un percorso: vuoto.
- **`crea_file_vuoto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`copia_file(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`copia_cartella(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`sposta_file(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`elimina_cartella(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`cartella_corrente(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`cambia_cartella(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`spazio_file(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`data_modifica_file(...)`** — Restituisce o calcola un dato temporale.
- **`data_accesso_file(...)`** — Restituisce o calcola un dato temporale.
- **`is_file_nascosto(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`conta_file_cartella(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`conta_cartelle(...)`** — Manipola o analizza il testo secondo l'operazione indicata dal nome.
- **`dimensione_cartella(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`crea_file_se_non_esiste(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`aggiungi_file(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`svuota_file(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`leggi_righe_file(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.

### Data e tempo

- **`ora(...)`** — Restituisce l'ora corrente.
- **`timestamp(...)`** — Restituisce un timestamp.
- **`anno(...)`** — Restituisce o calcola un dato temporale.
- **`mese(...)`** — Restituisce o calcola un dato temporale.
- **`giorno(...)`** — Restituisce o calcola un dato temporale.
- **`giorno_settimana(...)`** — Restituisce o calcola un dato temporale.
- **`minuto(...)`** — Restituisce o calcola un dato temporale.
- **`secondo(...)`** — Restituisce o calcola un dato temporale.
- **`ora_24(...)`** — Restituisce o calcola un dato temporale.
- **`giorno_anno(...)`** — Restituisce o calcola un dato temporale.
- **`settimana_anno(...)`** — Restituisce o calcola un dato temporale.
- **`giorno_mese(...)`** — Restituisce o calcola un dato temporale.
- **`giorno_anno_corrente(...)`** — Restituisce o calcola un dato temporale.
- **`anno_bisestile(...)`** — Restituisce o calcola un dato temporale.
- **`giorni_nel_mese(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`giorni_da_epoch(...)`** — Restituisce o calcola un dato temporale.
- **`millisecondi_epoch(...)`** — Restituisce o calcola un dato temporale.
- **`microsecondi_epoch(...)`** — Restituisce o calcola un dato temporale.
- **`nanosecondi_epoch(...)`** — Restituisce o calcola un dato temporale.
- **`cronometro_ms(...)`** — Restituisce o calcola un dato temporale.
- **`cronometro_secondi(...)`** — Restituisce o calcola un dato temporale.

### Altre funzioni

- **`limita(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`ordina(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`unici(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`minimo_due(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`massimo_due(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`percento_di(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`radice_cubica(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.
- **`potenza_due(...)`** — Esegue l'operazione matematica o di utilità indicata dal nome.

## 3. Funzioni generate automaticamente (700)

Queste funzioni vengono registrate da cicli nel sorgente. Ogni nome sotto è una funzione distinta e disponibile nell'ambiente globale della 3.0.0.

### Arrotondamento decimale — 100 funzioni

Firma: `arrotonda_decimali_N(numero)`; arrotonda a N cifre decimali.

- `arrotonda_decimali_0(numero)`
- `arrotonda_decimali_1(numero)`
- `arrotonda_decimali_2(numero)`
- `arrotonda_decimali_3(numero)`
- `arrotonda_decimali_4(numero)`
- `arrotonda_decimali_5(numero)`
- `arrotonda_decimali_6(numero)`
- `arrotonda_decimali_7(numero)`
- `arrotonda_decimali_8(numero)`
- `arrotonda_decimali_9(numero)`
- `arrotonda_decimali_10(numero)`
- `arrotonda_decimali_11(numero)`
- `arrotonda_decimali_12(numero)`
- `arrotonda_decimali_13(numero)`
- `arrotonda_decimali_14(numero)`
- `arrotonda_decimali_15(numero)`
- `arrotonda_decimali_16(numero)`
- `arrotonda_decimali_17(numero)`
- `arrotonda_decimali_18(numero)`
- `arrotonda_decimali_19(numero)`
- `arrotonda_decimali_20(numero)`
- `arrotonda_decimali_21(numero)`
- `arrotonda_decimali_22(numero)`
- `arrotonda_decimali_23(numero)`
- `arrotonda_decimali_24(numero)`
- `arrotonda_decimali_25(numero)`
- `arrotonda_decimali_26(numero)`
- `arrotonda_decimali_27(numero)`
- `arrotonda_decimali_28(numero)`
- `arrotonda_decimali_29(numero)`
- `arrotonda_decimali_30(numero)`
- `arrotonda_decimali_31(numero)`
- `arrotonda_decimali_32(numero)`
- `arrotonda_decimali_33(numero)`
- `arrotonda_decimali_34(numero)`
- `arrotonda_decimali_35(numero)`
- `arrotonda_decimali_36(numero)`
- `arrotonda_decimali_37(numero)`
- `arrotonda_decimali_38(numero)`
- `arrotonda_decimali_39(numero)`
- `arrotonda_decimali_40(numero)`
- `arrotonda_decimali_41(numero)`
- `arrotonda_decimali_42(numero)`
- `arrotonda_decimali_43(numero)`
- `arrotonda_decimali_44(numero)`
- `arrotonda_decimali_45(numero)`
- `arrotonda_decimali_46(numero)`
- `arrotonda_decimali_47(numero)`
- `arrotonda_decimali_48(numero)`
- `arrotonda_decimali_49(numero)`
- `arrotonda_decimali_50(numero)`
- `arrotonda_decimali_51(numero)`
- `arrotonda_decimali_52(numero)`
- `arrotonda_decimali_53(numero)`
- `arrotonda_decimali_54(numero)`
- `arrotonda_decimali_55(numero)`
- `arrotonda_decimali_56(numero)`
- `arrotonda_decimali_57(numero)`
- `arrotonda_decimali_58(numero)`
- `arrotonda_decimali_59(numero)`
- `arrotonda_decimali_60(numero)`
- `arrotonda_decimali_61(numero)`
- `arrotonda_decimali_62(numero)`
- `arrotonda_decimali_63(numero)`
- `arrotonda_decimali_64(numero)`
- `arrotonda_decimali_65(numero)`
- `arrotonda_decimali_66(numero)`
- `arrotonda_decimali_67(numero)`
- `arrotonda_decimali_68(numero)`
- `arrotonda_decimali_69(numero)`
- `arrotonda_decimali_70(numero)`
- `arrotonda_decimali_71(numero)`
- `arrotonda_decimali_72(numero)`
- `arrotonda_decimali_73(numero)`
- `arrotonda_decimali_74(numero)`
- `arrotonda_decimali_75(numero)`
- `arrotonda_decimali_76(numero)`
- `arrotonda_decimali_77(numero)`
- `arrotonda_decimali_78(numero)`
- `arrotonda_decimali_79(numero)`
- `arrotonda_decimali_80(numero)`
- `arrotonda_decimali_81(numero)`
- `arrotonda_decimali_82(numero)`
- `arrotonda_decimali_83(numero)`
- `arrotonda_decimali_84(numero)`
- `arrotonda_decimali_85(numero)`
- `arrotonda_decimali_86(numero)`
- `arrotonda_decimali_87(numero)`
- `arrotonda_decimali_88(numero)`
- `arrotonda_decimali_89(numero)`
- `arrotonda_decimali_90(numero)`
- `arrotonda_decimali_91(numero)`
- `arrotonda_decimali_92(numero)`
- `arrotonda_decimali_93(numero)`
- `arrotonda_decimali_94(numero)`
- `arrotonda_decimali_95(numero)`
- `arrotonda_decimali_96(numero)`
- `arrotonda_decimali_97(numero)`
- `arrotonda_decimali_98(numero)`
- `arrotonda_decimali_99(numero)`

### Conversione tra basi — 70 funzioni

Firma: `testo_base_N(intero)` converte in testo in base N; `numero_da_base_N(testo)` converte da base N a intero.

- `testo_base_2(intero)`
- `numero_da_base_2(testo)`
- `testo_base_3(intero)`
- `numero_da_base_3(testo)`
- `testo_base_4(intero)`
- `numero_da_base_4(testo)`
- `testo_base_5(intero)`
- `numero_da_base_5(testo)`
- `testo_base_6(intero)`
- `numero_da_base_6(testo)`
- `testo_base_7(intero)`
- `numero_da_base_7(testo)`
- `testo_base_8(intero)`
- `numero_da_base_8(testo)`
- `testo_base_9(intero)`
- `numero_da_base_9(testo)`
- `testo_base_10(intero)`
- `numero_da_base_10(testo)`
- `testo_base_11(intero)`
- `numero_da_base_11(testo)`
- `testo_base_12(intero)`
- `numero_da_base_12(testo)`
- `testo_base_13(intero)`
- `numero_da_base_13(testo)`
- `testo_base_14(intero)`
- `numero_da_base_14(testo)`
- `testo_base_15(intero)`
- `numero_da_base_15(testo)`
- `testo_base_16(intero)`
- `numero_da_base_16(testo)`
- `testo_base_17(intero)`
- `numero_da_base_17(testo)`
- `testo_base_18(intero)`
- `numero_da_base_18(testo)`
- `testo_base_19(intero)`
- `numero_da_base_19(testo)`
- `testo_base_20(intero)`
- `numero_da_base_20(testo)`
- `testo_base_21(intero)`
- `numero_da_base_21(testo)`
- `testo_base_22(intero)`
- `numero_da_base_22(testo)`
- `testo_base_23(intero)`
- `numero_da_base_23(testo)`
- `testo_base_24(intero)`
- `numero_da_base_24(testo)`
- `testo_base_25(intero)`
- `numero_da_base_25(testo)`
- `testo_base_26(intero)`
- `numero_da_base_26(testo)`
- `testo_base_27(intero)`
- `numero_da_base_27(testo)`
- `testo_base_28(intero)`
- `numero_da_base_28(testo)`
- `testo_base_29(intero)`
- `numero_da_base_29(testo)`
- `testo_base_30(intero)`
- `numero_da_base_30(testo)`
- `testo_base_31(intero)`
- `numero_da_base_31(testo)`
- `testo_base_32(intero)`
- `numero_da_base_32(testo)`
- `testo_base_33(intero)`
- `numero_da_base_33(testo)`
- `testo_base_34(intero)`
- `numero_da_base_34(testo)`
- `testo_base_35(intero)`
- `numero_da_base_35(testo)`
- `testo_base_36(intero)`
- `numero_da_base_36(testo)`

### Percentili — 100 funzioni

Firma: `percentile_N(lista_numerica)`; calcola il percentile N con interpolazione lineare tra gli elementi ordinati.

- `percentile_1(lista)`
- `percentile_2(lista)`
- `percentile_3(lista)`
- `percentile_4(lista)`
- `percentile_5(lista)`
- `percentile_6(lista)`
- `percentile_7(lista)`
- `percentile_8(lista)`
- `percentile_9(lista)`
- `percentile_10(lista)`
- `percentile_11(lista)`
- `percentile_12(lista)`
- `percentile_13(lista)`
- `percentile_14(lista)`
- `percentile_15(lista)`
- `percentile_16(lista)`
- `percentile_17(lista)`
- `percentile_18(lista)`
- `percentile_19(lista)`
- `percentile_20(lista)`
- `percentile_21(lista)`
- `percentile_22(lista)`
- `percentile_23(lista)`
- `percentile_24(lista)`
- `percentile_25(lista)`
- `percentile_26(lista)`
- `percentile_27(lista)`
- `percentile_28(lista)`
- `percentile_29(lista)`
- `percentile_30(lista)`
- `percentile_31(lista)`
- `percentile_32(lista)`
- `percentile_33(lista)`
- `percentile_34(lista)`
- `percentile_35(lista)`
- `percentile_36(lista)`
- `percentile_37(lista)`
- `percentile_38(lista)`
- `percentile_39(lista)`
- `percentile_40(lista)`
- `percentile_41(lista)`
- `percentile_42(lista)`
- `percentile_43(lista)`
- `percentile_44(lista)`
- `percentile_45(lista)`
- `percentile_46(lista)`
- `percentile_47(lista)`
- `percentile_48(lista)`
- `percentile_49(lista)`
- `percentile_50(lista)`
- `percentile_51(lista)`
- `percentile_52(lista)`
- `percentile_53(lista)`
- `percentile_54(lista)`
- `percentile_55(lista)`
- `percentile_56(lista)`
- `percentile_57(lista)`
- `percentile_58(lista)`
- `percentile_59(lista)`
- `percentile_60(lista)`
- `percentile_61(lista)`
- `percentile_62(lista)`
- `percentile_63(lista)`
- `percentile_64(lista)`
- `percentile_65(lista)`
- `percentile_66(lista)`
- `percentile_67(lista)`
- `percentile_68(lista)`
- `percentile_69(lista)`
- `percentile_70(lista)`
- `percentile_71(lista)`
- `percentile_72(lista)`
- `percentile_73(lista)`
- `percentile_74(lista)`
- `percentile_75(lista)`
- `percentile_76(lista)`
- `percentile_77(lista)`
- `percentile_78(lista)`
- `percentile_79(lista)`
- `percentile_80(lista)`
- `percentile_81(lista)`
- `percentile_82(lista)`
- `percentile_83(lista)`
- `percentile_84(lista)`
- `percentile_85(lista)`
- `percentile_86(lista)`
- `percentile_87(lista)`
- `percentile_88(lista)`
- `percentile_89(lista)`
- `percentile_90(lista)`
- `percentile_91(lista)`
- `percentile_92(lista)`
- `percentile_93(lista)`
- `percentile_94(lista)`
- `percentile_95(lista)`
- `percentile_96(lista)`
- `percentile_97(lista)`
- `percentile_98(lista)`
- `percentile_99(lista)`
- `percentile_100(lista)`

### Suddivisione di liste — 50 funzioni

Firma: `blocchi_lista_N(lista)`; divide la lista in sottoliste di N elementi, con ultimo blocco eventualmente più corto.

- `blocchi_lista_2(lista)`
- `blocchi_lista_3(lista)`
- `blocchi_lista_4(lista)`
- `blocchi_lista_5(lista)`
- `blocchi_lista_6(lista)`
- `blocchi_lista_7(lista)`
- `blocchi_lista_8(lista)`
- `blocchi_lista_9(lista)`
- `blocchi_lista_10(lista)`
- `blocchi_lista_11(lista)`
- `blocchi_lista_12(lista)`
- `blocchi_lista_13(lista)`
- `blocchi_lista_14(lista)`
- `blocchi_lista_15(lista)`
- `blocchi_lista_16(lista)`
- `blocchi_lista_17(lista)`
- `blocchi_lista_18(lista)`
- `blocchi_lista_19(lista)`
- `blocchi_lista_20(lista)`
- `blocchi_lista_21(lista)`
- `blocchi_lista_22(lista)`
- `blocchi_lista_23(lista)`
- `blocchi_lista_24(lista)`
- `blocchi_lista_25(lista)`
- `blocchi_lista_26(lista)`
- `blocchi_lista_27(lista)`
- `blocchi_lista_28(lista)`
- `blocchi_lista_29(lista)`
- `blocchi_lista_30(lista)`
- `blocchi_lista_31(lista)`
- `blocchi_lista_32(lista)`
- `blocchi_lista_33(lista)`
- `blocchi_lista_34(lista)`
- `blocchi_lista_35(lista)`
- `blocchi_lista_36(lista)`
- `blocchi_lista_37(lista)`
- `blocchi_lista_38(lista)`
- `blocchi_lista_39(lista)`
- `blocchi_lista_40(lista)`
- `blocchi_lista_41(lista)`
- `blocchi_lista_42(lista)`
- `blocchi_lista_43(lista)`
- `blocchi_lista_44(lista)`
- `blocchi_lista_45(lista)`
- `blocchi_lista_46(lista)`
- `blocchi_lista_47(lista)`
- `blocchi_lista_48(lista)`
- `blocchi_lista_49(lista)`
- `blocchi_lista_50(lista)`
- `blocchi_lista_51(lista)`

### Ripetizione di testo — 50 funzioni

Firma: `ripeti_testo_N(testo)`; ripete il testo N volte.

- `ripeti_testo_2(testo)`
- `ripeti_testo_3(testo)`
- `ripeti_testo_4(testo)`
- `ripeti_testo_5(testo)`
- `ripeti_testo_6(testo)`
- `ripeti_testo_7(testo)`
- `ripeti_testo_8(testo)`
- `ripeti_testo_9(testo)`
- `ripeti_testo_10(testo)`
- `ripeti_testo_11(testo)`
- `ripeti_testo_12(testo)`
- `ripeti_testo_13(testo)`
- `ripeti_testo_14(testo)`
- `ripeti_testo_15(testo)`
- `ripeti_testo_16(testo)`
- `ripeti_testo_17(testo)`
- `ripeti_testo_18(testo)`
- `ripeti_testo_19(testo)`
- `ripeti_testo_20(testo)`
- `ripeti_testo_21(testo)`
- `ripeti_testo_22(testo)`
- `ripeti_testo_23(testo)`
- `ripeti_testo_24(testo)`
- `ripeti_testo_25(testo)`
- `ripeti_testo_26(testo)`
- `ripeti_testo_27(testo)`
- `ripeti_testo_28(testo)`
- `ripeti_testo_29(testo)`
- `ripeti_testo_30(testo)`
- `ripeti_testo_31(testo)`
- `ripeti_testo_32(testo)`
- `ripeti_testo_33(testo)`
- `ripeti_testo_34(testo)`
- `ripeti_testo_35(testo)`
- `ripeti_testo_36(testo)`
- `ripeti_testo_37(testo)`
- `ripeti_testo_38(testo)`
- `ripeti_testo_39(testo)`
- `ripeti_testo_40(testo)`
- `ripeti_testo_41(testo)`
- `ripeti_testo_42(testo)`
- `ripeti_testo_43(testo)`
- `ripeti_testo_44(testo)`
- `ripeti_testo_45(testo)`
- `ripeti_testo_46(testo)`
- `ripeti_testo_47(testo)`
- `ripeti_testo_48(testo)`
- `ripeti_testo_49(testo)`
- `ripeti_testo_50(testo)`
- `ripeti_testo_51(testo)`

### Caratteri ASCII — 95 funzioni

Firma: `carattere_ascii_N()`; restituisce il carattere ASCII con codice decimale N (32–126).

- `carattere_ascii_32()`
- `carattere_ascii_33()`
- `carattere_ascii_34()`
- `carattere_ascii_35()`
- `carattere_ascii_36()`
- `carattere_ascii_37()`
- `carattere_ascii_38()`
- `carattere_ascii_39()`
- `carattere_ascii_40()`
- `carattere_ascii_41()`
- `carattere_ascii_42()`
- `carattere_ascii_43()`
- `carattere_ascii_44()`
- `carattere_ascii_45()`
- `carattere_ascii_46()`
- `carattere_ascii_47()`
- `carattere_ascii_48()`
- `carattere_ascii_49()`
- `carattere_ascii_50()`
- `carattere_ascii_51()`
- `carattere_ascii_52()`
- `carattere_ascii_53()`
- `carattere_ascii_54()`
- `carattere_ascii_55()`
- `carattere_ascii_56()`
- `carattere_ascii_57()`
- `carattere_ascii_58()`
- `carattere_ascii_59()`
- `carattere_ascii_60()`
- `carattere_ascii_61()`
- `carattere_ascii_62()`
- `carattere_ascii_63()`
- `carattere_ascii_64()`
- `carattere_ascii_65()`
- `carattere_ascii_66()`
- `carattere_ascii_67()`
- `carattere_ascii_68()`
- `carattere_ascii_69()`
- `carattere_ascii_70()`
- `carattere_ascii_71()`
- `carattere_ascii_72()`
- `carattere_ascii_73()`
- `carattere_ascii_74()`
- `carattere_ascii_75()`
- `carattere_ascii_76()`
- `carattere_ascii_77()`
- `carattere_ascii_78()`
- `carattere_ascii_79()`
- `carattere_ascii_80()`
- `carattere_ascii_81()`
- `carattere_ascii_82()`
- `carattere_ascii_83()`
- `carattere_ascii_84()`
- `carattere_ascii_85()`
- `carattere_ascii_86()`
- `carattere_ascii_87()`
- `carattere_ascii_88()`
- `carattere_ascii_89()`
- `carattere_ascii_90()`
- `carattere_ascii_91()`
- `carattere_ascii_92()`
- `carattere_ascii_93()`
- `carattere_ascii_94()`
- `carattere_ascii_95()`
- `carattere_ascii_96()`
- `carattere_ascii_97()`
- `carattere_ascii_98()`
- `carattere_ascii_99()`
- `carattere_ascii_100()`
- `carattere_ascii_101()`
- `carattere_ascii_102()`
- `carattere_ascii_103()`
- `carattere_ascii_104()`
- `carattere_ascii_105()`
- `carattere_ascii_106()`
- `carattere_ascii_107()`
- `carattere_ascii_108()`
- `carattere_ascii_109()`
- `carattere_ascii_110()`
- `carattere_ascii_111()`
- `carattere_ascii_112()`
- `carattere_ascii_113()`
- `carattere_ascii_114()`
- `carattere_ascii_115()`
- `carattere_ascii_116()`
- `carattere_ascii_117()`
- `carattere_ascii_118()`
- `carattere_ascii_119()`
- `carattere_ascii_120()`
- `carattere_ascii_121()`
- `carattere_ascii_122()`
- `carattere_ascii_123()`
- `carattere_ascii_124()`
- `carattere_ascii_125()`
- `carattere_ascii_126()`

### Numeri primi — 35 funzioni

Firma: `primi_N()`; restituisce una lista con i primi N numeri primi.

- `primi_1()`
- `primi_2()`
- `primi_3()`
- `primi_4()`
- `primi_5()`
- `primi_6()`
- `primi_7()`
- `primi_8()`
- `primi_9()`
- `primi_10()`
- `primi_11()`
- `primi_12()`
- `primi_13()`
- `primi_14()`
- `primi_15()`
- `primi_16()`
- `primi_17()`
- `primi_18()`
- `primi_19()`
- `primi_20()`
- `primi_21()`
- `primi_22()`
- `primi_23()`
- `primi_24()`
- `primi_25()`
- `primi_26()`
- `primi_27()`
- `primi_28()`
- `primi_29()`
- `primi_30()`
- `primi_31()`
- `primi_32()`
- `primi_33()`
- `primi_34()`
- `primi_35()`

### Allineamento testo — 200 funzioni

Firma: `testo_allinea_sinistra_N(testo[, riempimento])` e `testo_allinea_destra_N(testo[, riempimento])`; porta il testo alla larghezza minima N aggiungendo spazi o il carattere di riempimento. Nel sorgente i nomi sinistra/destra corrispondono rispettivamente a padding iniziale/finale.

- `testo_allinea_sinistra_1(testo[, riempimento])`
- `testo_allinea_destra_1(testo[, riempimento])`
- `testo_allinea_sinistra_2(testo[, riempimento])`
- `testo_allinea_destra_2(testo[, riempimento])`
- `testo_allinea_sinistra_3(testo[, riempimento])`
- `testo_allinea_destra_3(testo[, riempimento])`
- `testo_allinea_sinistra_4(testo[, riempimento])`
- `testo_allinea_destra_4(testo[, riempimento])`
- `testo_allinea_sinistra_5(testo[, riempimento])`
- `testo_allinea_destra_5(testo[, riempimento])`
- `testo_allinea_sinistra_6(testo[, riempimento])`
- `testo_allinea_destra_6(testo[, riempimento])`
- `testo_allinea_sinistra_7(testo[, riempimento])`
- `testo_allinea_destra_7(testo[, riempimento])`
- `testo_allinea_sinistra_8(testo[, riempimento])`
- `testo_allinea_destra_8(testo[, riempimento])`
- `testo_allinea_sinistra_9(testo[, riempimento])`
- `testo_allinea_destra_9(testo[, riempimento])`
- `testo_allinea_sinistra_10(testo[, riempimento])`
- `testo_allinea_destra_10(testo[, riempimento])`
- `testo_allinea_sinistra_11(testo[, riempimento])`
- `testo_allinea_destra_11(testo[, riempimento])`
- `testo_allinea_sinistra_12(testo[, riempimento])`
- `testo_allinea_destra_12(testo[, riempimento])`
- `testo_allinea_sinistra_13(testo[, riempimento])`
- `testo_allinea_destra_13(testo[, riempimento])`
- `testo_allinea_sinistra_14(testo[, riempimento])`
- `testo_allinea_destra_14(testo[, riempimento])`
- `testo_allinea_sinistra_15(testo[, riempimento])`
- `testo_allinea_destra_15(testo[, riempimento])`
- `testo_allinea_sinistra_16(testo[, riempimento])`
- `testo_allinea_destra_16(testo[, riempimento])`
- `testo_allinea_sinistra_17(testo[, riempimento])`
- `testo_allinea_destra_17(testo[, riempimento])`
- `testo_allinea_sinistra_18(testo[, riempimento])`
- `testo_allinea_destra_18(testo[, riempimento])`
- `testo_allinea_sinistra_19(testo[, riempimento])`
- `testo_allinea_destra_19(testo[, riempimento])`
- `testo_allinea_sinistra_20(testo[, riempimento])`
- `testo_allinea_destra_20(testo[, riempimento])`
- `testo_allinea_sinistra_21(testo[, riempimento])`
- `testo_allinea_destra_21(testo[, riempimento])`
- `testo_allinea_sinistra_22(testo[, riempimento])`
- `testo_allinea_destra_22(testo[, riempimento])`
- `testo_allinea_sinistra_23(testo[, riempimento])`
- `testo_allinea_destra_23(testo[, riempimento])`
- `testo_allinea_sinistra_24(testo[, riempimento])`
- `testo_allinea_destra_24(testo[, riempimento])`
- `testo_allinea_sinistra_25(testo[, riempimento])`
- `testo_allinea_destra_25(testo[, riempimento])`
- `testo_allinea_sinistra_26(testo[, riempimento])`
- `testo_allinea_destra_26(testo[, riempimento])`
- `testo_allinea_sinistra_27(testo[, riempimento])`
- `testo_allinea_destra_27(testo[, riempimento])`
- `testo_allinea_sinistra_28(testo[, riempimento])`
- `testo_allinea_destra_28(testo[, riempimento])`
- `testo_allinea_sinistra_29(testo[, riempimento])`
- `testo_allinea_destra_29(testo[, riempimento])`
- `testo_allinea_sinistra_30(testo[, riempimento])`
- `testo_allinea_destra_30(testo[, riempimento])`
- `testo_allinea_sinistra_31(testo[, riempimento])`
- `testo_allinea_destra_31(testo[, riempimento])`
- `testo_allinea_sinistra_32(testo[, riempimento])`
- `testo_allinea_destra_32(testo[, riempimento])`
- `testo_allinea_sinistra_33(testo[, riempimento])`
- `testo_allinea_destra_33(testo[, riempimento])`
- `testo_allinea_sinistra_34(testo[, riempimento])`
- `testo_allinea_destra_34(testo[, riempimento])`
- `testo_allinea_sinistra_35(testo[, riempimento])`
- `testo_allinea_destra_35(testo[, riempimento])`
- `testo_allinea_sinistra_36(testo[, riempimento])`
- `testo_allinea_destra_36(testo[, riempimento])`
- `testo_allinea_sinistra_37(testo[, riempimento])`
- `testo_allinea_destra_37(testo[, riempimento])`
- `testo_allinea_sinistra_38(testo[, riempimento])`
- `testo_allinea_destra_38(testo[, riempimento])`
- `testo_allinea_sinistra_39(testo[, riempimento])`
- `testo_allinea_destra_39(testo[, riempimento])`
- `testo_allinea_sinistra_40(testo[, riempimento])`
- `testo_allinea_destra_40(testo[, riempimento])`
- `testo_allinea_sinistra_41(testo[, riempimento])`
- `testo_allinea_destra_41(testo[, riempimento])`
- `testo_allinea_sinistra_42(testo[, riempimento])`
- `testo_allinea_destra_42(testo[, riempimento])`
- `testo_allinea_sinistra_43(testo[, riempimento])`
- `testo_allinea_destra_43(testo[, riempimento])`
- `testo_allinea_sinistra_44(testo[, riempimento])`
- `testo_allinea_destra_44(testo[, riempimento])`
- `testo_allinea_sinistra_45(testo[, riempimento])`
- `testo_allinea_destra_45(testo[, riempimento])`
- `testo_allinea_sinistra_46(testo[, riempimento])`
- `testo_allinea_destra_46(testo[, riempimento])`
- `testo_allinea_sinistra_47(testo[, riempimento])`
- `testo_allinea_destra_47(testo[, riempimento])`
- `testo_allinea_sinistra_48(testo[, riempimento])`
- `testo_allinea_destra_48(testo[, riempimento])`
- `testo_allinea_sinistra_49(testo[, riempimento])`
- `testo_allinea_destra_49(testo[, riempimento])`
- `testo_allinea_sinistra_50(testo[, riempimento])`
- `testo_allinea_destra_50(testo[, riempimento])`
- `testo_allinea_sinistra_51(testo[, riempimento])`
- `testo_allinea_destra_51(testo[, riempimento])`
- `testo_allinea_sinistra_52(testo[, riempimento])`
- `testo_allinea_destra_52(testo[, riempimento])`
- `testo_allinea_sinistra_53(testo[, riempimento])`
- `testo_allinea_destra_53(testo[, riempimento])`
- `testo_allinea_sinistra_54(testo[, riempimento])`
- `testo_allinea_destra_54(testo[, riempimento])`
- `testo_allinea_sinistra_55(testo[, riempimento])`
- `testo_allinea_destra_55(testo[, riempimento])`
- `testo_allinea_sinistra_56(testo[, riempimento])`
- `testo_allinea_destra_56(testo[, riempimento])`
- `testo_allinea_sinistra_57(testo[, riempimento])`
- `testo_allinea_destra_57(testo[, riempimento])`
- `testo_allinea_sinistra_58(testo[, riempimento])`
- `testo_allinea_destra_58(testo[, riempimento])`
- `testo_allinea_sinistra_59(testo[, riempimento])`
- `testo_allinea_destra_59(testo[, riempimento])`
- `testo_allinea_sinistra_60(testo[, riempimento])`
- `testo_allinea_destra_60(testo[, riempimento])`
- `testo_allinea_sinistra_61(testo[, riempimento])`
- `testo_allinea_destra_61(testo[, riempimento])`
- `testo_allinea_sinistra_62(testo[, riempimento])`
- `testo_allinea_destra_62(testo[, riempimento])`
- `testo_allinea_sinistra_63(testo[, riempimento])`
- `testo_allinea_destra_63(testo[, riempimento])`
- `testo_allinea_sinistra_64(testo[, riempimento])`
- `testo_allinea_destra_64(testo[, riempimento])`
- `testo_allinea_sinistra_65(testo[, riempimento])`
- `testo_allinea_destra_65(testo[, riempimento])`
- `testo_allinea_sinistra_66(testo[, riempimento])`
- `testo_allinea_destra_66(testo[, riempimento])`
- `testo_allinea_sinistra_67(testo[, riempimento])`
- `testo_allinea_destra_67(testo[, riempimento])`
- `testo_allinea_sinistra_68(testo[, riempimento])`
- `testo_allinea_destra_68(testo[, riempimento])`
- `testo_allinea_sinistra_69(testo[, riempimento])`
- `testo_allinea_destra_69(testo[, riempimento])`
- `testo_allinea_sinistra_70(testo[, riempimento])`
- `testo_allinea_destra_70(testo[, riempimento])`
- `testo_allinea_sinistra_71(testo[, riempimento])`
- `testo_allinea_destra_71(testo[, riempimento])`
- `testo_allinea_sinistra_72(testo[, riempimento])`
- `testo_allinea_destra_72(testo[, riempimento])`
- `testo_allinea_sinistra_73(testo[, riempimento])`
- `testo_allinea_destra_73(testo[, riempimento])`
- `testo_allinea_sinistra_74(testo[, riempimento])`
- `testo_allinea_destra_74(testo[, riempimento])`
- `testo_allinea_sinistra_75(testo[, riempimento])`
- `testo_allinea_destra_75(testo[, riempimento])`
- `testo_allinea_sinistra_76(testo[, riempimento])`
- `testo_allinea_destra_76(testo[, riempimento])`
- `testo_allinea_sinistra_77(testo[, riempimento])`
- `testo_allinea_destra_77(testo[, riempimento])`
- `testo_allinea_sinistra_78(testo[, riempimento])`
- `testo_allinea_destra_78(testo[, riempimento])`
- `testo_allinea_sinistra_79(testo[, riempimento])`
- `testo_allinea_destra_79(testo[, riempimento])`
- `testo_allinea_sinistra_80(testo[, riempimento])`
- `testo_allinea_destra_80(testo[, riempimento])`
- `testo_allinea_sinistra_81(testo[, riempimento])`
- `testo_allinea_destra_81(testo[, riempimento])`
- `testo_allinea_sinistra_82(testo[, riempimento])`
- `testo_allinea_destra_82(testo[, riempimento])`
- `testo_allinea_sinistra_83(testo[, riempimento])`
- `testo_allinea_destra_83(testo[, riempimento])`
- `testo_allinea_sinistra_84(testo[, riempimento])`
- `testo_allinea_destra_84(testo[, riempimento])`
- `testo_allinea_sinistra_85(testo[, riempimento])`
- `testo_allinea_destra_85(testo[, riempimento])`
- `testo_allinea_sinistra_86(testo[, riempimento])`
- `testo_allinea_destra_86(testo[, riempimento])`
- `testo_allinea_sinistra_87(testo[, riempimento])`
- `testo_allinea_destra_87(testo[, riempimento])`
- `testo_allinea_sinistra_88(testo[, riempimento])`
- `testo_allinea_destra_88(testo[, riempimento])`
- `testo_allinea_sinistra_89(testo[, riempimento])`
- `testo_allinea_destra_89(testo[, riempimento])`
- `testo_allinea_sinistra_90(testo[, riempimento])`
- `testo_allinea_destra_90(testo[, riempimento])`
- `testo_allinea_sinistra_91(testo[, riempimento])`
- `testo_allinea_destra_91(testo[, riempimento])`
- `testo_allinea_sinistra_92(testo[, riempimento])`
- `testo_allinea_destra_92(testo[, riempimento])`
- `testo_allinea_sinistra_93(testo[, riempimento])`
- `testo_allinea_destra_93(testo[, riempimento])`
- `testo_allinea_sinistra_94(testo[, riempimento])`
- `testo_allinea_destra_94(testo[, riempimento])`
- `testo_allinea_sinistra_95(testo[, riempimento])`
- `testo_allinea_destra_95(testo[, riempimento])`
- `testo_allinea_sinistra_96(testo[, riempimento])`
- `testo_allinea_destra_96(testo[, riempimento])`
- `testo_allinea_sinistra_97(testo[, riempimento])`
- `testo_allinea_destra_97(testo[, riempimento])`
- `testo_allinea_sinistra_98(testo[, riempimento])`
- `testo_allinea_destra_98(testo[, riempimento])`
- `testo_allinea_sinistra_99(testo[, riempimento])`
- `testo_allinea_destra_99(testo[, riempimento])`
- `testo_allinea_sinistra_100(testo[, riempimento])`
- `testo_allinea_destra_100(testo[, riempimento])`

## 4. Costanti globali (non conteggiate tra le 987 funzioni)

- `PI` — costante numerica π.
- `E` — costante numerica di Nepero.
- `VER` — testo della versione, `3.0.0`.

## 5. Nota di accuratezza

Il conteggio 287 + 700 = 987 corrisponde alle registrazioni esplicite e alle famiglie generate nel blocco finale di `install()` in `davidescript.cpp` della branch `V3.0.0`. Questo dizionario è un indice completo dei nomi e delle famiglie; per una reference API rigorosa, le firme e i casi limite delle 287 funzioni esplicite vanno completati controllando ciascuna lambda. Non attribuire a una funzione parametri facoltativi se non sono indicati dal sorgente.

Repository: https://github.com/tabletdavsam-star/DavideScript/tree/V3.0.0
