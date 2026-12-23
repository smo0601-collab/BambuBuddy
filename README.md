# BambuBuddy

Zeigt den Zustand deines Bambu-Lab-Druckers auf einem **CYD 2,8"** (ESP32-2432S028): Fortschritt als großer Ring, Restzeit und Fertig-Uhrzeit, Düse und Bett, AMS-Farben. Alles auf Deutsch, eingestellt wird im Browser.

- Drei Ansichten: Ring, Karten, Anzeigen, im Hoch- und Querformat
- Uhr als Bildschirmschoner, Nachtmodus, Randleuchten, RGB-LED und Lautsprecher
- Verbindung per LAN oder Bambu Cloud, bis zu zwei Drucker (der zweite ist experimentell)
- Druckverlauf mit Statistik, Kammerlicht-Automatik, Fehlermeldungen
- Online-Update aus diesem Repository

## Installieren

1. Unter [Releases](https://github.com/smo0601-collab/BambuBuddy/releases/latest) die Datei `BambuBuddy-cyd-…-Full.bin` laden.
2. Das CYD per USB anschließen und die Datei mit einem ESP32-Flasher an Adresse `0x0` schreiben, zum Beispiel im Browser (Chrome oder Edge) mit [esptool-js](https://espressif.github.io/esptool-js/). **Dabei werden alle Einstellungen gelöscht.**
3. Mit dem WLAN `BambuBuddy-…` verbinden. Passwort und Adresse stehen auf dem Display.
4. Dein WLAN auswählen. Danach zeigt das Display die IP-Adresse der Weboberfläche.

## Aktualisieren

In der Weboberfläche unter **System → Online-Update**. Einstellungen bleiben erhalten. Ohne Internet geht es auch von Hand: `BambuBuddy-cyd-…-ota.bin` unter **System → Update aus Datei** hochladen.

## Selbst bauen

```
pip install platformio
pio run -e cyd
```

## Neue Version veröffentlichen

1. `FW_VERSION` in `include/config.h` erhöhen und den Commit nach `main` bringen.
2. Auf GitHub unter **Releases → Draft a new release** einen neuen Tag mit derselben Version anlegen (zum Beispiel `v1.8`) und auf **Publish release** klicken.

GitHub Actions baut dann die Dateien und hängt sie nach einigen Minuten an das Release. Danach finden die Geräte das Update. Passt der Tag nicht zu `FW_VERSION`, bricht der Bau ab.

## Herkunft und Lizenz

BambuBuddy baut auf [BambuHelper](https://github.com/Keralots/BambuHelper) v3.9.5 von Rafał Stolarek auf und steht wie dieses unter der [MIT-Lizenz](LICENSE). Die Lizenzen der verwendeten Bibliotheken stehen in [`include/licenses.h`](include/licenses.h) und auf dem Gerät unter `/licenses`.

Kein Produkt von Bambu Lab und nicht mit Bambu Lab verbunden.
