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

### Named Pipes (FIFO)

Der Server erstellt zwei lokale FIFOs unter `./BS3_request.fifo`
(Client -> Server) und `./BS3_response.fifo` (Server -> Client), da
Named Pipes unidirektional arbeiten.

Der Austausch erfolgt in zwei Phasen, um Deadlocks und Wettrennen
(Race Conditions) beim erneuten Öffnen der FIFOs zu vermeiden:

1. Anfrage-FIFO in passender Reihenfolge öffnen (Server lesend,
   Client schreibend), Nachricht übertragen und `request_fd` direkt
   danach schließen.
2. Erst anschließend die Antwort-FIFO öffnen (Server schreibend,
   Client lesend), Antwort übertragen und `response_fd` schließen.

Dabei verwendet der Server dieselben gemeinsamen Funktionen wie bei den
Unix Domain Sockets (`receive_message()`, `prepare_response()` und
`send_message()`), ergänzt die Nachricht um „ von Server“ und sendet
sie über die Antwort-FIFO zurück. Mehrere Clients werden nacheinander
bedient.

Bei Ctrl+C wird der Server beendet und beide FIFO-Dateien werden entfernt.

## Kompilierung und Ausführung

```bash
make

./server -t socket
./client -t socket -m "Hallo BS Kurs"

./server -t fifo
./client -t fifo -m "Hallo BS Kurs"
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