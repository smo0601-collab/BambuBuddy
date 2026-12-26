# BambuBuddy

**Der Statusbildschirm für deinen Bambu-Lab-Drucker, auf einem CYD 2,8" für wenige Euro.** Du siehst quer durch den Raum, wie weit der Druck ist und wann er fertig wird. Alles auf Deutsch, eingestellt wird im Browser.

![Die Ring-Ansicht beim Drucken, nach dem Druck und im Leerlauf](docs/bilder/display-ring.png)

**Inhalt:** [Was es kann](#was-es-kann) · [Was du brauchst](#was-du-brauchst) · [Installieren](#installieren) · [Drucker verbinden](#drucker-verbinden) · [Aktualisieren](#aktualisieren) · [Ausführliche Anleitung](docs/ANLEITUNG.md) · [Probleme lösen](docs/ANLEITUNG.md#probleme-lösen)

## Was es kann

- **Fortschritt auf einen Blick:** großer Ring mit Prozent, Restzeit und Uhrzeit, wann der Druck fertig ist
- **Temperaturen und Filament:** Düse, Bett und die Farben im AMS, das benutzte Fach ist umrahmt
- **Klare Farben:** Gelb bei Pause und Abbruch, Rot bei Fehlern, Orange solange noch geheizt wird
- **Drei Ansichten:** Ring, Karten und Anzeigen, im Hoch- und Querformat
- **Bildschirmschoner mit Uhr**, Nachtmodus und Randleuchten bei Druckende
- **Druckverlauf** mit Dauer, Ergebnis und Statistik
- **Kammerlicht** von Hand oder automatisch schalten
- **Meldungen** über Lautsprecher und die RGB-LED auf der Rückseite
- **Passwortschutz** für die Weboberfläche
- **Online-Update** direkt aus der Weboberfläche

![Heizen, Filamentwechsel, Pause, Abbruch, Fehler und zwei Drucker](docs/bilder/display-zustaende.png)

![Die Ring-Ansicht im Querformat](docs/bilder/display-querformat.png)

### Die Weboberfläche

Du öffnest sie im Browser, am PC oder am Handy. Fast jede Änderung wird sofort gespeichert und erscheint direkt auf dem Display.

![Übersicht mit Live-Status und Druckverlauf](docs/bilder/web-uebersicht.png)

![Ersteinrichtung, Übersicht und Anzeige auf dem Handy](docs/bilder/handy.png)

## Was du brauchst

- Ein **CYD 2,8"** mit der Aufschrift **ESP32-2432S028** („Cheap Yellow Display“). Andere Größen und Boards funktionieren mit dieser Firmware nicht.
- Ein **USB-Datenkabel**. Reine Ladekabel gehen nicht.
- Ein **WLAN mit 2,4 GHz**. Reine 5-GHz-Netze sieht das Gerät nicht.
- Einen **Bambu-Lab-Drucker**, erreichbar im Heimnetz oder über die Bambu Cloud.

## Installieren

> [!WARNING]
> Bei der Installation per USB werden alle Einstellungen auf dem Gerät gelöscht. Läuft BambuBuddy schon, nimm das [Online-Update](#aktualisieren).

**1. Firmware laden.** Öffne die [neueste Version](https://github.com/smo0601-collab/BambuBuddy/releases/latest) und lade die Datei `BambuBuddy-cyd-…-Full.bin`.

**2. Aufspielen.** Das geht im Browser mit Chrome oder Edge am PC:

1. CYD per USB anschließen und [esptool-js](https://espressif.github.io/esptool-js/) öffnen.
2. Unter „Program“ die Baudrate **115200** wählen, auf „Connect“ klicken und den USB-Anschluss auswählen.
3. Als „Flash Address“ **0x0** eintragen, die Full.bin wählen und auf „Program“ klicken.
4. Warten, bis der Vorgang fertig ist, dann das CYD kurz vom Strom trennen.

**3. Ins WLAN bringen.**

1. Verbinde dein Handy mit dem WLAN `BambuBuddy-XXXX`. Name und Passwort stehen auf dem Display.
2. Öffnet sich die Einrichtungsseite nicht von selbst, rufe die Adresse auf, die das Display zeigt.
3. Wähle dein WLAN aus, gib das Passwort ein und tippe auf „Speichern und verbinden“.
4. Das Gerät startet neu und zeigt seine IP-Adresse. Die gibst du im Browser ein.

## Drucker verbinden

Öffne die Weboberfläche und gehe auf **Drucker**. Es gibt zwei Wege:

| | LAN | Bambu Cloud |
|---|---|---|
| **Geeignet, wenn** | Drucker und CYD im selben Heimnetz sind | der Drucker woanders steht oder LAN nicht klappt |
| **Du brauchst** | IP-Adresse, Seriennummer, LAN-Zugangscode | Bambu-Konto und Seriennummer |
| **Daten laufen** | nur im Heimnetz | über die Server von Bambu Lab |

Tippe auf „Netzwerk durchsuchen“ oder „Meine Drucker (Cloud)“, dann musst du die Seriennummer nicht abtippen. Schritt für Schritt steht alles in der [Anleitung](docs/ANLEITUNG.md#drucker-verbinden).

## Aktualisieren

**System → Online-Update → Nach Updates suchen → Jetzt installieren.** Deine Einstellungen bleiben erhalten. Schalte das Gerät währenddessen nicht aus.

Ohne Internet geht es auch von Hand: Lade `BambuBuddy-cyd-…-ota.bin` und spiele sie unter **System → Update aus Datei** ein.

<details>
<summary><b>Für Entwickler: selbst bauen und Versionen veröffentlichen</b></summary>

```
pip install platformio
pio run -e cyd                  # bauen
pio run -e cyd -t upload        # bauen und per USB aufspielen
```

Eine neue Version veröffentlichst du so:

1. `FW_VERSION` in `include/config.h` erhöhen und den Commit nach `main` bringen.
2. Auf GitHub unter **Releases → Draft a new release** einen neuen Tag mit derselben Version anlegen (zum Beispiel `v1.8`) und auf **Publish release** klicken.

GitHub Actions baut dann die Dateien und hängt sie nach einigen Minuten an das Release. Danach finden die Geräte das Update. Passt der Tag nicht zu `FW_VERSION`, bricht der Bau ab.

| Ordner | Inhalt |
|---|---|
| `src/` | Firmware, die Ring-Ansicht steht in `ring_view.inc` |
| `web/` | Weboberfläche |
| `include/` | Einstellungen, Layouts, Schriften |
| `docs/` | Anleitung und Bilder |

</details>

## Herkunft und Lizenz

BambuBuddy baut auf [BambuHelper](https://github.com/Keralots/BambuHelper) v3.9.5 von Rafał Stolarek auf und steht wie dieses unter der [MIT-Lizenz](LICENSE). Die Lizenzen der verwendeten Bibliotheken stehen in [`include/licenses.h`](include/licenses.h) und auf dem Gerät unter `/licenses`.

Kein Produkt von Bambu Lab und nicht mit Bambu Lab verbunden. Die Bilder zeigen Beispieldaten.
