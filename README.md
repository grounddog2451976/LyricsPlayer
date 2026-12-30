# LyricsPlayer (Qt 6 Cross-Platform Edition)
**LyricsPlayer** ist eine plattformübergreifende C++17-Desktop-Anwendung auf Basis von **Qt 6** und **CMake** zur Verwaltung, Wiedergabe und Tag- sowie Songtext-Bearbeitung lokaler Musiksammlungen unter **Windows, Linux und macOS**.
---
## Inhaltsverzeichnis
1. [Funktionsumfang](#funktionsumfang)
2. [Architektur & Technologie-Stack](#architektur--technologie-stack)
3. [Projektstruktur](#projektstruktur)
4. [Systemvoraussetzungen & Build-Anleitung](#systemvoraussetzungen--build-anleitung)
5. [Windows-Setup erstellen (Inno Setup)](#windows-setup-erstellen-inno-setup)
6. [Konfiguration (`LyricsPlayer.ini`)](#konfiguration-lyricsplayerini)
7. [Datenbankschema (SQLite3)](#datenbankschema-sqlite3)
8. [Bedienung & Tastenkürzel](#bedienung--tastenkürzel)
---
## Funktionsumfang
### Musikbibliothek & Hochgeschwindigkeits-Scanner
* **Multi-Format-Unterstützung:** Rekursives Einlesen und Abspielen von **MP3**, **FLAC**, **OGG**, **M4A** und **MP4**.
* **Asynchroner Hintergrund-Scan (`QtConcurrent`):** Durchsucht Verzeichnisse ohne Blockieren der Benutzeroberfläche, unterstützt sofortiges Abbrechen und schreibt Metadaten in **500er-SQLite-Transaktionspaketen** für konstant hohe Geschwindigkeit.
* **Echtzeit-Suche & Baumansicht:** Hierarchische Darstellung nach *Interpret → Album → Titel* (`QTreeWidget`) auf pergamentfarbenem Hintergrund mit Live-Filterung und Statistik-Anzeige.
* **Plattformübergreifendes Kontextmenü:**
* Datei im nativen Dateimanager markieren (**Windows Explorer** `/select`, **macOS Finder** `open -R`, **Linux-Dateimanager** über `QDesktopServices`)
* Album-Cover laden, löschen oder direkt in Audiodateien einbetten
* Songtexte (`.lrc`) gezielt nachladen
* **M3U-Playlists** generieren & **PDF-Songbooks** exportieren
### Audio-Player & Benutzerdefinierte Qt-Widgets (`QPainter`)
* **Wiedergabe-Modi:** *Normal*, *Repeat*, *Repeat 1x* und *Shuffle*.
* **Custom Widgets:**
* **Lyrics-Ansicht (`CWatermarkListWidget` + `CLyricsItemDelegate`):** Darstellung mit stufenlos regulierbarem Pergament-Wasserzeichen (`0–255`), frei wählbarer Schriftart/Größe/Stil sowie linksbündigen Zeitstempeln neben zentriertem Liedtext.
* **Wellenform-Anzeige (`CWaveformWidget`):** Visualisierung der Audio-Wellenform mit Klick-Navigation.
* **Marquee-Lauftext (`CMarqueeWidget`) & 3D-Dodekaeder (`CDodecaWidget`):** Kontinuierlich scrollende Titelanzeige und rotierendes rotes 3D-Drahtgittermodell (`RGB(255, 0, 0)`).
* **Cover-Vorschau (`CCoverPreviewDlg`):** Vergrößertes Detailfenster beim Anklicken des Album-Covers.
* **Sofort-Tooltips (`CInstantToolTipStyle`):** Zeigt Hilfetexte ohne Verzögerung (`0 ms`) auf sämtlichen Bedienelementen – inklusive ComboBoxen, Checkboxen und deaktivierten Schaltflächen.
### Metadaten- & LRC-Karaoke-Editor
* **Tag-Editor:** Direktes Lesen und Schreiben von **ID3v2.3 / ID3v2.4** (MP3), **Vorbis Comments** (FLAC, OGG) und **iTunes-Atoms** (M4A/MP4) für *Titel, Interpret, Album, Genre, Komponist, Track #* und *Jahr*. Der Speicher-Button aktiviert sich automatisch erst bei tatsächlichen Änderungen.
* **LRC-Zeitstempel-Editor:** Live-Synchronisation von Songtexten während der Wiedergabe per Button oder **Leertaste** (`[mm:ss.xx]`), Löschen einzelner/aller Zeitstempel und Speichern als `.lrc`-Datei.
* **Online-Metadaten & Cover-Abruf:** Hintergrund-Abfrage fehlender Cover (`cover.jpg` / `Folder.jpg`) und synchronisierter Lyrics über **iTunes**, **MusicBrainz**, **Deezer** und **LRCGet / LRCLIB**.
### Integrierter Audio-Recorder (`CRecordAudioDlg`)
* Automatische Anpassung an unterstützte Hardware-Audioformate (`QMediaDevices` / `QAudioSource`), Live-Wellenform-Anzeige, Pause/Fortsetzen sowie Export als **WAV** (unkomprimiertes PCM) oder **MP3**.
* **Automatischer FFmpeg-Downloader:** Sucht beim MP3-Export im konfigurierten `FFmpeg/DownloadDir`, im Arbeitsverzeichnis, im Programmordner und im System-`PATH`. Fehlt FFmpeg, wird das passende Paket heruntergeladen, entpackt und direkt zur Konvertierung genutzt.
---
## Architektur & Technologie-Stack
| Komponente | Technologie |
| :--- | :--- |
| **Sprache** | C++17 |
| **Framework** | Qt 6 (`Widgets`, `Multimedia`, `Network`, `Concurrent`) |
| **Build-System** | CMake (≥ 3.16) mit `AUTOMOC`, `AUTORCC`, `AUTOUIC` |
| **Grafik & Rendering** | `QPainter`, `QStyledItemDelegate`, `QProxyStyle` |
| **Datenbank** | SQLite3 (eingebettet über `sqlite3.c` / `sqlite3.h`, WAL-Modus) |
| **Multithreading** | `QtConcurrent::run` + `std::atomic` + `QTimer`-UI-Synchronisation |
---
## Projektstruktur
```text
LyricsPlayer/
├── CMakeLists.txt              # Plattformübergreifende CMake-Konfiguration
├── LyricsPlayerSetup.iss       # Inno-Setup-Skript für den Windows-Installer
└── LyricsPlayer/
├── main.cpp                # QApplication-Einstiegspunkt & Programm-Icon
├── LyricsPlayer.qrc        # Eingebettete Qt-Ressourcen (Icons, Wasserzeichen)
├── app_icon.rc             # Windows-Explorer-Icon (res/vinyl.ico)
├── PlatformCompat.h        # Plattformübergreifende Typ- & String-Definitionen
├── AudioLibraryCore.h/.cpp # SQLite-Backend, Tag-Parser & Online-APIs
├── ExtraDialogs.h / .cpp   # Cover-Vorschau, Track-Info & PDF/M3U-Helfer
├── RecordAudioDlg.h / .cpp # Audio-Recorder (WAV/MP3) inkl. FFmpeg-Downloader
├── LyricsPlayerDlg.h / .cpp# Hauptfenster, Player, Custom Widgets & Editoren
├── sqlite3.h / sqlite3.c   # Eingebettete SQLite3-Datenbank-Engine
└── res/                    # Icons & Grafiken (vinyl.ico, play.ico, save.ico, ...)
```
---
## Systemvoraussetzungen & Build-Anleitung
### Voraussetzungen
* **Compiler:** C++17-kompatibler Compiler (MSVC 2022/2026, GCC oder Clang)
* **Qt:** Qt 6.5 oder neuer (inkl. `QtMultimedia`, `QtNetwork`, `QtConcurrent`)
* **CMake:** Version 3.16 oder neuer
### Windows (Visual Studio / CMake)
1. Projektordner in Visual Studio öffnen (oder über die Developer-Eingabeaufforderung bauen):
```cmd
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="E:/Qt/6.12.1/msvc2022_64"
cmake --build build --config Release
cmake --install build --prefix out/install/x64-release
```
2. `windeployqt` kopiert beim Build automatisch alle benötigten Qt-DLLs und Multimedia-Plugins in das Zielverzeichnis.
### Linux (Ubuntu / Debian / Mint)
1. Abhängigkeiten installieren:
```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev qt6-multimedia-dev
```
2. Projekt kompilieren und starten:
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j\$(nproc)
./build/LyricsPlayer
```
### macOS
1. Qt 6 und CMake über Homebrew installieren:
```bash
brew install cmake qt@6
```
2. App-Bundle kompilieren:
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="\$(brew --prefix qt@6)"
cmake --build build
open build/LyricsPlayer.app
```
---
## Windows-Setup erstellen (Inno Setup)
1. Projekt im Modus **Release (`x64-release`)** erstellen und über CMake installieren (`out/install/x64-release`).
2. `LyricsPlayerSetup.iss` mit **Inno Setup 6** öffnen und mit **`F9`** kompilieren.
3. Der fertige Installer (`LyricsPlayer_Setup_x64_qt_win32.exe`) installiert das Programm ohne Administratorrechte (`PrivilegesRequired=lowest`) in das lokale Benutzerverzeichnis (`%LocalAppData%\Programs\LyricsPlayer`) und bindet eine vorhandene `LyricsPlayer.ini` mit ein, ohne bestehende Benutzerkonfigurationen bei Updates zu überschreiben.
---
## Konfiguration (`LyricsPlayer.ini`)
Existiert beim Programmstart noch keine `LyricsPlayer.ini` im Arbeitsverzeichnis, wird sie einmalig mit Standardwerten erzeugt. Bereits bestehende Dateien sowie benutzerdefinierte Werte (z. B. `FFmpeg/DownloadUrl`) werden nicht überschrieben.
```ini
[Database]
LastDbPath=MusicLibrary.db
[Audio]
Volume=50
[OnlineSources]
UseItunes=1
UseMusicBrainz=1
UseDeezer=1
UseLrcGet=1
[LyricsAppearance]
WatermarkAlpha=0.1294
FontName=Georgia
FontSize=11
FontBold=0
FontItalic=0
[FFmpeg]
DownloadDir=.
DownloadUrl=https://github.com
```
---
## Datenbankschema (SQLite3)
```sql
CREATE TABLE IF NOT EXISTS Tracks (
Id INTEGER PRIMARY KEY AUTOINCREMENT,
Artist TEXT NOT NULL,
Album TEXT NOT NULL,
Title TEXT NOT NULL,
FilePath TEXT UNIQUE NOT NULL
);
```
---
## Bedienung & Tastenkürzel
* **Leertaste (während Wiedergabe):** Setzt einen neuen Zeitstempel (`[mm:ss.xx]`) in der aktuell ausgewählten Lyrics-Zeile und springt automatisch zur nächsten Zeile.
* **Klick auf Cover-Bild:** Öffnet das vergrößerte Cover-Vorschaufenster (`CCoverPreviewDlg`).
* **Rechtsklick im Musikbaum:** Öffnet das Kontextmenü für Interpret, Album oder Einzeltitel (Cover verwalten, Lyrics nachladen, M3U/PDF erstellen, im Dateimanager anzeigen).
* **Schieberegler unten rechts:** Steuert die Transparenz des Pergament-Wasserzeichens in Echtzeit.
