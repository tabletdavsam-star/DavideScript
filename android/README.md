# DavideScript Android 3.0

Progetto Android Studio nativo. L'app non implementa un linguaggio alternativo: compila e richiama il motore C++17 di DavideScript, condiviso con Windows e Linux.

## Aprire e compilare con Android Studio

1. Clona il repository e seleziona il branch `V3.0.0`.
2. In Android Studio scegli **Open** e seleziona la cartella `android/`.
3. Installa da **Tools → SDK Manager**:
   - Android SDK Platform 35
   - Android SDK Build-Tools 35.0.0
   - Android NDK 27.2.12479018
   - CMake 3.22.1
4. Configura Gradle 8.9 e JDK 17 quando richiesto da Android Studio, quindi esegui **Sync Project with Gradle Files**.
5. Seleziona la configurazione `app` e premi **Run** oppure **Build → Build Bundle(s) / APK(s) → Build APK(s)**.

Non è necessario generare l'APK su GitHub Actions. La compilazione si esegue nel tuo Android Studio.

## Funzioni presenti nella base Android

- Editor .ScriptD con font monospazio.
- Nuovo file, apertura/importazione e salvataggio.
- Importazione di un'intera cartella progetto tramite il selettore documenti Android.
- Esportazione della cartella progetto.
- Esplorazione dei file del progetto e apertura dei file .ScriptD.
- Importazione di una cartella plugin contenente `main.ScriptD`; l'app la copia nel progetto e inserisce il comando originale `usa_plugin "plugins/NOME"` all'inizio dello script.
- Controllo sintattico tramite il parser originale.
- Esecuzione tramite JNI e console di output/errori.
- ABI Android arm64-v8a, armeabi-v7a e x86_64.

## Motore condiviso

Il CMake compila direttamente `../../../../../davidescript.cpp`, cioè il file sorgente principale del repository. Non esiste una copia Android separata dell'interprete: le modifiche al motore sono quindi condivise.

## Limiti da completare prima di dichiarare la compatibilità totale

Il linguaggio e il runtime sono gli stessi, ma non tutte le capacità del sistema operativo desktop esistono su Android. Restano da sviluppare/testare: adapter per API specifiche di Windows/Linux, input interattivo per `leggi()`, evidenziazione della sintassi, diagnostica visuale con posizione, esecuzione annullabile, gestione avanzata dei plugin e test su dispositivi fisici. I programmi che dipendono da GUI desktop, eseguibili nativi o API non disponibili su Android non possono essere garantiti come compatibili senza adapter.

L'app lavora nella propria area privata e usa il selettore documenti Android per importare/esportare file e cartelle.
