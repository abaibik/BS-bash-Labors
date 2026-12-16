# Laborversuch 3 – Interprozesskommunikation

## Ziel

Ziel dieses Laborversuchs ist die Entwicklung einer Client-Server-Anwendung
in C, bei der zwei Prozesse auf demselben Rechner miteinander kommunizieren.

## Unix Domain Socket

### Implementierung

Für die Kommunikation wird ein Unix Domain Socket mit AF_UNIX und
SOCK_STREAM verwendet. Die Kommunikation erfolgt bidirektional über
eine Verbindung.

Der Socket wird unter dem Pfad ./BS3.sock erstellt.

### Ablauf des Servers

1. socket() erstellt einen Socket.
2. bind() verbindet den Socket mit einem lokalen Pfad.
3. listen() aktiviert den Socket für eingehende Verbindungen.
4. accept() wartet auf eine Client-Verbindung.
5. read() liest die Nachricht des Clients.
6. Der Server ergänzt die Nachricht um " von Server".
7. write() sendet die Antwort an den Client.
8. close() schließt die Client-Verbindung.
9. Der Server wartet auf den nächsten Client.

Beim Beenden mit Ctrl+C wird der Server-Socket geschlossen
und die Socket-Datei mit unlink() entfernt.

### Ablauf des Clients

1. socket() erstellt einen Socket.
2. connect() stellt die Verbindung zum Server her.
3. write() sendet die Nachricht.
4. shutdown(SHUT_WR) beendet die Schreibrichtung.
5. read() empfängt die Antwort des Servers.
6. close() schließt die Verbindung.

### Fehlerbehandlung

- Überprüfung der Kommandozeilenargumente
- Überprüfung der Rückgabewerte der Systemaufrufe
- Behandlung unvollständiger Schreibvorgänge
- Begrenzung der Nachrichtenlänge auf 1024 Bytes
- Behandlung von SIGPIPE bei Verbindungsabbrüchen
- Behandlung von SIGINT beim Beenden des Servers

## Kompilierung

```bash
make
```

Zum Entfernen der ausführbaren Dateien:

```bash
make clean
```

## Ausführung

Server und Client werden in zwei separaten Terminals
aus demselben Verzeichnis gestartet.

### Server

```bash
./server -t socket
```

### Client

```bash
./client -t socket -m "Hallo BS Kurs"
```

### Beispielantwort

```text
Server response: Hallo BS Kurs von Server
```

## Tests

Folgende Testfälle wurden durchgeführt:

| Testfall | Ergebnis |
|---|---|
| Normale Nachricht | Erfolgreich |
| Leere Nachricht | Erfolgreich |
| Nachricht mit 200 Bytes | Erfolgreich |
| Nachricht mit 1024 Bytes | Erfolgreich |
| Nachricht mit 1025 Bytes | Fehlermeldung erhalten |
| Client ohne laufenden Server | Fehlermeldung erhalten |
| Ungültige Kommandozeilenargumente | Fehlermeldung erhalten |
| Mehrere Clients nacheinander | Erfolgreich |
| Beenden mit Ctrl+C | Erfolgreich |
| Erneuter Serverstart | Erfolgreich |