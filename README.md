# LyricsPlayer (MFC / Win32 Edition)
**LyricsPlayer** ist eine native Windows-Desktop-Anwendung in C++17 (MFC / Win32) zur Verwaltung, Wiedergabe und Tag- sowie Songtext-Bearbeitung lokaler Musiksammlungen.
---
## Inhaltsverzeichnis
1. [Funktionsumfang](#funktionsumfang)
2. [Architektur & Technologie-Stack](#architektur--technologie-stack)
3. [Projektstruktur](#projektstruktur)
4. [Systemvoraussetzungen & Build-Anleitung](#systemvoraussetzungen--build-anleitung)
5. [Konfiguration (`LyricsPlayer.ini`)](#konfiguration-lyricsplayerini)
6. [Datenbankschema (SQLite3)](#datenbankschema-sqlite3)
7. [Bedienung & Tastenkürzel](#bedienung--tastenkürzel)
---
## Funktionsumfang
### Musikbibliothek & Datenbankverwaltung
* **Multi-Format-Scanner:** Rekursives Einlesen von **MP3**, **FLAC**, **OGG**, **M4A** und **MP4** inklusive Unterstützung für physische Ordner und virtuelle Windows-Bibliotheken (`IShellLibrary`).
* **Echtzeit-Suche & Baumansicht:** Hierarchische Darstellung nach *Interpret → Album → Titel* (`CTreeCtrl`) mit sofortiger Filterung und Live-Statistik.
* **Multi-Datenbank-fähig:** Beliebige `.db`-Dateien können geöffnet, neu angelegt, aktualisiert oder geleert werden.
* **Kontextmenü-Aktionen:**
* Datei im Windows-Explorer markieren (`/select`)
* Album-Cover laden, löschen oder direkt in Audiodateien einbetten
* Songtexte (`.lrc`) gezielt nachladen
* **M3U-Playlists** generieren
* **PDF-Songbooks** (Liedtexte) exportieren
### Audio-Player & Visualisierung
* **Wiedergabe-Modi:** *Normal*, *Repeat*, *Repeat 1x* und *Shuffle*.
* **Visuelle Elemente (GDI+):**
* **Lyrics-Ansicht (`CWatermarkListBox`):** Owner-Drawn-Listbox mit konfigurierbarem Pergament-Wasserzeichen (stufenlose Alpha-Transparenz `0–255`), frei wählbarer Schriftart/Größe und automatischer Hervorhebung der aktuellen Textzeile.
* **Wellenform-Anzeige:** Darstellung der Audio-Wellenform mit Klick-Navigation.
* **Animierter Marquee-Lauftext & 3D-Dodekaeder:** Kontinuierliche Titelanzeige und rotierendes 3D-Wireframe-Objekt.
* **Cover-Vorschau (`CCoverPreviewDlg`):** Zentriertes Vollbild-/Detailfenster beim Anklicken des Album-Covers.
### Metadaten- & LRC-Karaoke-Editor
* **Tag-Editor:** Direktes Lesen und Schreiben von **ID3v2.3 / ID3v2.4** (MP3), **Vorbis Comments** (FLAC, OGG) und **iTunes-Atoms** (M4A/MP4) für *Titel, Interpret, Album, Genre, Komponist, Track #* und *Jahr* (inkl. Batch-Bearbeitung auf Album-Ebene).
* **LRC-Zeitstempel-Editor:** Live-Synchronisation von Songtexten während der Wiedergabe per Button oder **Leertaste** (`[mm:ss.xx]`), Löschen einzelner/aller Zeitstempel und Speichern als `.lrc`-Datei.
* **Automatische Online-Vervollständigung:** Hintergrund-Abfrage fehlender Cover (`cover.jpg` / `Folder.jpg`) und synchronisierter Lyrics über **iTunes**, **MusicBrainz**, **Deezer** und **LRCGet / LRCLIB**.
### Integrierter Audio-Recorder (`CRecordAudioDlg`)
* Auswahl des Aufnahmegeräts, Live-Pegel-/Wellenform-Darstellung, Pause/Fortsetzen sowie Export als **WAV** (unkomprimiertes PCM) oder **MP3**.
---
## Architektur & Technologie-Stack
| Komponente | Technologie |
| :--- | :--- |
| **Sprache** | C++17 (MSVC) |
| **UI-Framework** | Microsoft Foundation Classes (MFC) & Win32 API |
| **Grafik & Rendering** | GDI+ (`Gdiplus::Graphics`, `ColorMatrix`, Owner-Drawn Controls) |
| **Datenbank** | SQLite3 (eingebettet über `sqlite3.c` / `sqlite3.h`) |
| **Netzwerk** | WinHTTP / WinINet für REST-API-Abfragen & Cover-Downloads |
| **Multithreading** | `AfxBeginThread` mit synchronisierten `WM_USER_*`-Nachrichten |
---
## Projektstruktur
```text
LyricsPlayer/
├── LyricsPlayer.sln            # Visual Studio Projektmappe
├── LyricsPlayer/
│   ├── LyricsPlayer.vcxproj    # Projektkonfiguration (Win32 / x64)
│   ├── stdafx.h / stdafx.cpp   # Vorkompilierte Header & GDI+/STL-Includes
│   ├── resource.h              # Dialog-, Control- und Menü-IDs
│   ├── LyricsPlayer.rc         # Win32-Ressourcen (Dialoge, Icons, Bitmaps)
│   ├── LyricsPlayer.h / .cpp   # CWinApp-Einstiegspunkt & GDI+-Initialisierung
│   ├── LyricsPlayerDlg.h / .cpp# Hauptdialog, Player-Logik, Tag- & LRC-Editor
│   ├── AudioLibraryCore.h/.cpp # Datenbank-Zugriff, Tag-Parser & Online-APIs
│   ├── CoverPreviewDlg.h / .cpp# Modales Cover-Vorschaufenster
│   ├── RecordAudioDlg.h / .cpp # Integrierter Audio-Recorder (WAV/MP3)
│   ├── sqlite3.h / sqlite3.c   # Eingebettete SQLite3-Datenbank-Engine
│   └── res/                    # Icons (vinyl.ico, play.ico, save.ico, ...)
```
---
## Systemvoraussetzungen & Build-Anleitung
### Voraussetzungen
* **Betriebssystem:** Windows 10 oder Windows 11 (x64 empfohlen)
* **IDE:** Visual Studio 2019 / 2022 / 2026 mit installierter Komponente **„C++ MFC für die neuesten Buildtools“**
* **C++-Standard:** ISO C++17 (`/std:c++17`)
### Kompilieren in Visual Studio
1. `LyricsPlayer.sln` in Visual Studio öffnen.
2. In der Symbolleiste **Release** und **x64** auswählen.
3. Unter *Projekteigenschaften → C/C++ → Präprozessor* sicherstellen, dass `_SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING` gesetzt ist (und `QT_LIBRARY` **nicht** definiert ist).
4. Projektmappe über **Erstellen → Projektmappe erstellen** (`Strg + Umschalt + B`) kompilieren.
5. Die fertige Anwendung liegt anschließend unter `x64\Release\LyricsPlayer.exe`.
---
## Konfiguration (`LyricsPlayer.ini`)
Beim ersten Start legt die Anwendung automatisch eine portable `LyricsPlayer.ini` im aktuellen Arbeitsverzeichnis an:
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
* **Leertaste (während Wiedergabe):** Setzt einen neuen Zeitstempel (`[mm:ss.xx]`) in der aktuell markierten Lyrics-Zeile und springt zur nächsten Zeile.
* **Klick auf Cover-Bild:** Öffnet die vergrößerte Cover-Vorschau (`CCoverPreviewDlg`).
* **Rechtsklick im Musikbaum:** Öffnet das Kontextmenü für Interpret, Album oder Einzeltitel (Cover verwalten, Lyrics laden, M3U/PDF erstellen, Explorer öffnen).
* **Schieberegler unten rechts:** Steuert die Transparenz des Hintergrund-Wasserzeichens in der Lyrics-Anzeige in Echtzeit.
