# Laborversuch 3 – Interprozesskommunikation

## Beschreibung

Client-Server-Anwendung in C zur Kommunikation zwischen zwei Prozessen
auf demselben Rechner mittels Unix Domain Sockets und Named Pipes (FIFO).

## Projektstruktur

| Datei | Beschreibung |
|---|---|
| server.c | Serverimplementierung und Verarbeitung der Anfragen |
| client.c | Clientimplementierung und Nachrichtenaustausch |
| message.h | Nachrichtenstruktur und Nachrichtentypen |
| ipc.h | Gemeinsame Kommunikationsfunktionen |
| Makefile | Automatisierte Kompilierung |

## Nachrichtenformat

Beide IPC-Mechanismen verwenden ein gemeinsames Nachrichtenformat
(Message Envelope) mit drei Feldern:

- `type` – Nachrichtentyp (MSG_TEXT oder MSG_ERROR)
- `size` – Länge des Inhalts in Bytes
- `content` – Nachrichteninhalt (max. 1024 Bytes)

Zuerst wird der Nachrichtenkopf (8 Bytes) übertragen,
anschließend der Nachrichteninhalt.

## Unix Domain Socket

Der Server erstellt einen lokalen Socket unter `./BS3.sock` und wartet
auf eingehende Verbindungen. Der Client verbindet sich mit dem Server
und sendet eine Textnachricht.

Der Server ergänzt die Nachricht um „ von Server“ und sendet sie
über dieselbe Verbindung zurück. Mehrere Clients werden nacheinander
bedient.

Bei Ctrl+C wird der Server beendet und die Socket-Datei entfernt.

## Kompilierung und Ausführung

```bash
make

./server -t socket
./client -t socket -m "Hallo BS Kurs"
```

Server und Client werden in separaten Terminals gestartet.

```bash
make clean
```

## Fehlerbehandlung und Tests

Die Anwendung überprüft Kommandozeilenargumente, Nachrichtengrößen
und die Rückgabewerte der Systemaufrufe.

Beispielhafte Testfälle:

- Normale und leere Nachrichten
- Überschreitung der maximalen Nachrichtenlänge
- Ungültige Kommandozeilenargumente
- Verbindungsfehler
- Mehrere aufeinanderfolgende Client-Verbindungen
- Beenden des Servers mit Ctrl+C