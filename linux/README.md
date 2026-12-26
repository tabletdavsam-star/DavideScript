# DavideScript 3.0 — Linux

## Pacchetti

- **Debian/Ubuntu (amd64):** pacchetto `.deb`.
- **Portable:** archivio `.tar.gz`, senza installazione obbligatoria.

## Installazione portable

Estrai l'archivio e lancia:

```sh
./install.sh
```

Per installare in un percorso diverso:

```sh
PREFIX="$HOME/.local" ./install.sh
```

Il percorso predefinito è `~/.local`, quindi non servono privilegi amministrativi.
Per installare in un percorso di sistema, usa ad esempio:

```sh
sudo env PREFIX=/usr/local ./install.sh
```

Per rimuovere la copia installata con lo stesso prefisso:

```sh
./uninstall.sh
```

## Esecuzione senza installazione

Dopo aver estratto l'archivio:

```sh
./bin/DavideScript --version
./bin/DavideScript percorso/al/programma.ScriptD
```

Il motore è compilato per Linux x86_64 e non include dipendenze runtime esterne oltre alla libreria standard C++ e al runtime del sistema.
