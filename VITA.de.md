# Guimo für PS Vita

[English](VITA.md)

Vita-Version des Linux-Ports [guimo-port-public](https://github.com/experimentos-aleatorios/guimo-port-public).
Dekompilierung und Linux-Port stammen von dort. Guimo ist (c) 1997 Jack in the Box Computing.
**Spieldaten sind nicht enthalten**, du brauchst deine eigene Kopie.

Stand: im Emulator Vita3K getestet, noch nicht auf echter Hardware. Kein Level wurde regulär bis zum
Ende gespielt, Bosskämpfe sind ungetestet.

## Installation
Du brauchst eine Vita, auf der Homebrew läuft.
1. `guimo.vpk` ([Download](https://github.com/schwabischetechnik/guimo-port-public/releases)) mit VitaShell installieren.
2. `GUIMO.JBC` und `GUIMO.DNA` aus deiner Kopie des Spiels nach `ux0:data/guimo/` kopieren.

## Steuerung
| Taste | Im Spiel | In Menüs |
|---|---|---|
| Steuerkreuz / linker Stick | laufen, springen, ducken | Auswahl |
| Kreuz | springen | bestätigen / Ja |
| Quadrat, R | schießen | bestätigen |
| Kreis | Waffe wechseln | zurück / Nein |
| Dreieck | Eggy | - |
| L | Schild | - |
| Select (halten) | Karte | - |
| Start | Pause | - |
| Start + Select | Level verlassen | - |

In der Levelauswahl: hoch = Speichern, runter = Laden. „Setup“ ist ein kleines Level mit Schaltern.

## Bildmodus
Standard ist Vollbild mit 960x544. Für den originalen 4:3-Ausschnitt die Datei
`ux0:data/guimo/guimo.cfg` mit dem Inhalt `--scale 1` anlegen.

## Hilfe bei Problemen
- **„Game data not found“**: `GUIMO.JBC` muss direkt in `ux0:data/guimo/` liegen, nicht in einem Unterordner.
- **„Guimo stopped with an error“** oder andere Fehler: in `ux0:data/guimo/log.txt` nachsehen. Die Datei
  wird beim nächsten Start überschrieben, also vorher sichern.
- **Einstellungen zurücksetzen**: `ux0:data/guimo/GUIMO.SET` löschen. Dabei geht auch der Spielstand verloren.

Für eine [Fehlermeldung](https://github.com/schwabischetechnik/guimo-port-public/issues) bitte angeben: Vita-Modell und Firmware, Version der Spieldaten,
was du gemacht hast, und `log.txt`. Bitte keine Spieldaten anhängen.

Bauanleitung: siehe [VITA.md](VITA.md#build).
