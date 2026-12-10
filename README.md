# Cardputer-Notes-ADV
A small Notes App for Cardputer ADV and M5Launcher

# Fertige Firmware
 
 .pio/build/cardputer-adv/firmware.bin

# M5Stack Cardputer ADV – Tagebuch (SD-Card Diary)

Eine schlanke, eigenständige Notiz/Tagebuch-Firmware für den **M5Stack Cardputer ADV** (Stamp-S3A, 8 MB Flash, kein PSRAM), optimiert für den Start über den **M5Launcher** und die dauerhafte Speicherung auf der microSD-Karte.

## Features

* **Direkte Texteingabe:** Einträge direkt über die eingebaute Cardputer-Tastatur schreiben und speichern.
* **SD-Karten-Speicherung:** Alle Einträge werden übersichtlich als Klartext in `/diary/diary.txt` abgelegt (getrennt durch `---`) und lassen sich auch jederzeit am PC öffnen oder sichern.
* **Einfache Navigation:** Durch bestehende Einträge blättern und neue Einträge anhängen.
* **M5Launcher-Integration:** Schneller Rücksprung in den M5Launcher per Tastenkombination.

## Installation (M5Launcher)

1. Die fertige `.bin`-Datei aus dem Release (oder nach dem Kompilieren aus `.pio/build/cardputer-adv/firmware.bin`) auf die **microSD-Karte** kopieren (z. B. als `notes.bin`).
2. Den **M5Stack Cardputer ADV** einschalten und im **M5Launcher** unter **SD** die Datei auswählen.
3. Beim ersten Start legt die Firmware automatisch den Ordner `/diary/` und die Datei `/diary/diary.txt` auf der SD-Karte an.

## Steuerung & Tastenbelegung

* **Ansicht (Lesemodus):**
  * `;` / `.`: Vorheriger / Nächster Eintrag
  * `N` oder `Enter`: Neuen Eintrag verfassen
  * `R`: Datei von der SD-Karte neu laden
* **Eingabemodus (Neuer Eintrag):**
  * `Enter`: Eintrag speichern
  * `Del`: Letztes Zeichen löschen
* **System:**
  * `Fn + ` ``: Neustart zurück in den **M5Launcher**

## Selbst kompilieren (PlatformIO)

1. Repository klonen und in **VS Code** mit installierter **PlatformIO IDE** öffnen.
2. Sicherstellen, dass `platformio.ini` (für `esp32-s3-devkitc-1`, 8 MB Flash, ohne PSRAM) im Projektordner liegt.
3. Kompilieren:
   ```powershell
   pio run

  