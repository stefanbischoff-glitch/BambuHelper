# BambuHelper auf dem ELECROW Rotary Display 2.1 V1.1 installieren

Diese Firmware ist für das runde ELECROW CrowPanel 2.1 V1.1 mit 480 × 480 Pixeln, ESP32-S3 und 16 MB Flash gebaut. Das GitHub-Actions-Artefakt enthält eine Full-BIN für die USB-Installation und eine OTA-BIN zur Aktualisierung einer laufenden BambuHelper-Installation.

## Laufende Installation aktualisieren und WLAN-Daten behalten

1. Entpacke das Artefakt und öffne die IP-Adresse deines CrowPanels im Browser.
2. Öffne **Firmware update** und wähle `BambuHelper-elecrow_rotary_21_v11-ota.bin`. Bestätige mit **Upload firmware**. Die OTA-Datei wird in den zweiten App-Slot geschrieben. Das WLAN und die Druckereinstellungen liegen in einer separaten Partition und bleiben gespeichert.
3. Warte auf den automatischen Neustart und öffne die Weboberfläche erneut. Prüfe danach, ob der P1S verbunden ist und die Schrift auch beim Wechsel der Anzeige ruhig bleibt.

Verwende die Full-BIN für eine Erstinstallation oder Wiederherstellung per USB. Das Flashen der vollständigen Datei ab `0x0` überschreibt auch die Einstellungen. Falls du die bisherige Installation sichern möchtest, folge dem optionalen Sicherungsschritt unten.

## macOS vorbereiten

1. Lade das ZIP-Artefakt herunter und entpacke es. Öffne Terminal im entpackten Ordner und prüfe die Datei mit `shasum -a 256 -c SHA256SUMS.txt`. Das Ergebnis sollte `OK` lauten.
2. Schließe das CrowPanel mit einem USB-Datenkabel an. Ermittle seinen Port mit `ls /dev/cu.*`. Der USB-Port heißt häufig `/dev/cu.usbmodem…`. Vergleiche die Ausgabe mit abgezogenem Gerät, falls mehrere Ports erscheinen.
3. Installiere esptool in einer virtuellen Python-Umgebung. Ersetze den Beispielport im letzten Befehl durch deinen tatsächlichen Port.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install 'esptool>=5,<6'
PORT=/dev/cu.usbmodem1101
python -m esptool --chip esp32s3 --port "$PORT" flash-id
```

Der Befehl sollte einen ESP32-S3 und 16 MB Flash erkennen. Wenn die Verbindung scheitert, schließe gegebenenfalls den seriellen Monitor. Halte dann **BOOT** gedrückt, drücke kurz **RESET**, lasse zuerst **RESET** und dann **BOOT** los. Ermittle den Port danach erneut, da macOS ihn im Download-Modus neu zuweisen kann. [Elecrow-Anleitung zum Download-Modus](https://github.com/Elecrow-RD/CrowPanel-2.1inch-HMI-ESP32-Rotary-Display-480-480-IPS-Round-Touch-Knob-Screen/blob/ab19dc1ac4f3ebadc72ac42a9c80797d6870720e/factory_firmware/firmware/Firmware_Download_Instructions.md)

## Sichern und flashen

Optional kannst du den vollständigen Flash-Inhalt vor der Installation sichern. Die Sicherung kann Zugangsdaten enthalten und sollte lokal bleiben.

```sh
python -m esptool --chip esp32s3 --port "$PORT" --baud 460800 read-flash 0x0 0x1000000 elecrow-backup.bin
```

Schreibe die Full-BIN ab Adresse `0x0`. Bei Übertragungsfehlern wiederhole den Befehl mit `--baud 115200`.

```sh
python -m esptool --chip esp32s3 --port "$PORT" --baud 460800 write-flash 0x0 BambuHelper-ELECROW-Rotary-2.1-V1.1-Full.bin
```

Drücke nach erfolgreichem Flashen kurz **RESET**, falls das Board im Download-Modus bleibt.

## Bambu Lab P1S verbinden

1. Verbinde deinen Mac mit dem WLAN `BambuHelper-XXXX`. Das Standardkennwort lautet `bambu1234`.
2. Öffne `http://192.168.4.1`, trage dein 2,4-GHz-WLAN ein und speichere. CrowPanel und P1S müssen sich im lokalen Netzwerk erreichen können.
3. Verbinde deinen Mac wieder mit deinem Heimnetz und öffne die IP-Adresse, die das CrowPanel anzeigt.
4. Wähle **LAN Direct** und gib die IP-Adresse des P1S, seine vollständige Seriennummer und den achtstelligen LAN-Zugangscode aus den Drucker-Netzwerkeinstellungen ein. Speichere die Einstellungen und prüfe, ob Druckerstatus und Temperaturen erscheinen.

Durch Antippen wechselst du mit der Standardbelegung die Ansicht oder weckst das Display. Drehe den Ring im Uhrzeigersinn für die nächste Ansicht und gegen den Uhrzeigersinn für die vorherige. Der Ring wechselt zwischen Druckerstatus, AMS-Details (wenn ein AMS verfügbar ist) und Uhr. Die Displayhelligkeit lässt sich in der Weboberfläche einstellen. Drücken verwendet dieselbe konfigurierbare Tastenaktion wie die anderen BambuHelper-Gerätetasten. Der Build prüft die Firmware auf Kompilierbarkeit. Bild, Farbreihenfolge, Touch-Koordinaten und Eingaben müssen am Gerät geprüft werden.
