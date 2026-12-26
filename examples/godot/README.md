# Esempio Godot + DavideScript

Questa prima integrazione usa Godot 4 come client TCP e DavideScript come server TCP.

## 1. Avvia DavideScript

Dalla cartella principale del repository esegui:

~~~sh
./DavideScript examples/godot/connessione.ScriptD
~~~

Su Windows:

~~~bat
DavideScript.exe examples\godot\connessione.ScriptD
~~~

Il server ascolta su 127.0.0.1:4242 e aspetta il client.

## 2. Collega Godot

Copia GodotConnector.gd nel progetto Godot 4. In Godot crea un nodo (per esempio DavideScriptConnection), assegna questo script al nodo e avvia il progetto.

In alternativa, registralo come Autoload da Project > Project Settings > Globals > Autoload per averlo disponibile in tutte le scene.

## 3. Verifica

Godot si collega automaticamente e invia CIAO_DA_GODOT. DavideScript risponde con CIAO_DA_DAVIDESCRIPT; Godot stampa il messaggio ricevuto nell'Output.

## Protocollo

Ogni messaggio è una riga UTF-8 terminata da newline. Questa versione dimostrativa usa testo semplice; in seguito potremo definire messaggi JSON tipizzati per invocare funzioni di gioco, leggere proprietà e ricevere eventi.
