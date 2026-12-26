# BambuBuddy: Ausführliche Anleitung

[Zurück zur Startseite](../README.md)

- [Das Display lesen](#das-display-lesen)
- [Drucker verbinden](#drucker-verbinden)
- [Übersicht](#übersicht)
- [Drucker](#drucker)
- [Anzeige](#anzeige)
- [Ruhezustand & Uhr](#ruhezustand--uhr)
- [Gerät](#gerät)
- [System](#system)
- [Probleme lösen](#probleme-lösen)

## Das Display lesen

![Die Ring-Ansicht](bilder/display-ring.png)

| Stelle | Bedeutung |
|---|---|
| Oben links | Name des Druckers |
| Oben rechts | Status, zum Beispiel DRUCKT, PAUSE oder FERTIG. Ein rotes ERR steht für einen Druckerfehler. |
| Ring und Zahl | Fortschritt in Prozent |
| „noch 2h 05m“ | Restzeit laut Drucker |
| Blaue Uhrzeit | Dann ist der Druck fertig. An einem anderen Tag steht der Wochentag davor. |
| Zeile unter dem Ring | Dateiname. In Grün steht dort, was der Drucker gerade tut, zum Beispiel „Filamentwechsel“. |
| Farbige Felder | Filamente im AMS. Das umrahmte Fach wird gerade benutzt, leere Fächer haben nur einen Rand. |
| Unten | Düse und Bett. Orange heißt: wird noch aufgeheizt. |

**Nach dem Druck** zeigt der volle Ring die Druckdauer und die Uhrzeit des Endes. **Im Leerlauf** steht die Uhrzeit im Ring.

![Weitere Zustände](bilder/display-zustaende.png)

Sind zwei Drucker verbunden, zeigen zwei kleine Punkte über dem Ring, welcher gerade zu sehen ist.

### Tippen auf das Display

| Geste | Voreinstellung |
|---|---|
| Tippen | „Smart“: weckt das Display, schließt Meldungen und zeigt im Leerlauf die AMS-Seite. Sind zwei Drucker verbunden, wechselt es zum nächsten. |
| Doppeltippen | nichts |
| Halten | Helligkeit der Status-LED, wenn sie eingeschaltet ist |

Alle drei Gesten kannst du unter **Anzeige → Touch** ändern.

## Drucker verbinden

![Die Seite Drucker](bilder/web-drucker.png)

### Per LAN

1. Suche am Drucker in den Netzwerk-Einstellungen die **IP-Adresse** und den **LAN-Zugangscode** (8 Zeichen).
2. Wähle in der Weboberfläche unter **Drucker** die Verbindungsart **LAN**.
3. Tippe auf **Netzwerk durchsuchen**. Seriennummer und IP-Adresse werden eingetragen. Findet die Suche nichts, trage beides von Hand ein.
4. Gib den Zugangscode ein und tippe auf **Speichern & verbinden**.

Gib dem Drucker im Router am besten eine feste IP-Adresse, sonst kann sie sich ändern. Verbindet sich das Gerät, zeigt aber keine Daten, muss bei manchen Druckern der **Entwicklermodus** eingeschaltet sein.

### Per Bambu Cloud

1. Wähle die Verbindungsart **Bambu Cloud** und deine **Region**.
2. Melde dich an: mit einem **Code per E-Mail** oder mit Passwort. Beim Code wird kein Passwort übertragen.
3. Tippe auf **Meine Drucker (Cloud)** und wähle deinen Drucker aus.
4. Tippe auf **Speichern & verbinden**.

Die Anmeldung läuft nach etwa drei Monaten ab. Mit „Passwort merken“ erneuert das Gerät sie selbst. Das geht nur ohne Zwei-Faktor-Anmeldung.

> [!IMPORTANT]
> Die Weboberfläche läuft über unverschlüsseltes HTTP. Gib dein Bambu-Passwort nur in einem Netzwerk ein, dem du vertraust, oder nimm den Code per E-Mail.

BambuBuddy liest den Status des Druckers. Gesteuert wird nur das Kammerlicht.

## Übersicht

![Die Übersicht](bilder/web-uebersicht.png)

- **Status:** Fortschritt, Restzeit, Schicht, Temperaturen und AMS-Farben. Die Werte aktualisieren sich von selbst.
- **Fehler:** Aktuelle Meldungen des Druckers mit Code und Link ins Bambu-Wiki. Die Texte stammen von Bambu und sind englisch.
- **Druckverlauf:** Die letzten 12 Drucke und eine Gesamtstatistik. Startet das Gerät mitten im Druck neu, bleibt dessen Dauer unbekannt.

## Drucker

Neben der Verbindung findest du hier:

- **Kammerlicht:** bei Druckstart einschalten, nach dem Druck ausschalten, auf Wunsch mit Verzögerung. Während eines Drucks schaltet BambuBuddy es nie aus.
- **Fehlermeldungen:** was bei einem Druckerfehler passiert, zum Beispiel Ton, LED oder Fehlerbildschirm. „Erklärungen aus dem Internet“ lädt die Fehlertexte von `keralots.github.io` in deinen Browser. Du kannst das abschalten.
- **Zweiter Drucker:** experimentell, weil das CYD wenig Arbeitsspeicher hat. Stürzt das Gerät ab, schalte ihn wieder aus.

## Anzeige

![Die Seite Anzeige](bilder/web-anzeige.png)

- **Druckansicht:** **Ring** (groß und klar), **Karten** (kompakt, viele Infos) oder **Anzeigen** (sechs Skalen, die du selbst belegst).
- **Vorschau:** zeigt den Ring mit deinen Farben, bevor du aufs Display schaust.
- **Bildschirm:** Ausrichtung, Helligkeit und ein Nachtmodus, der zu festen Zeiten dimmt.
- **Farben:** fünf Vorlagen, dazu jede Farbe einzeln.

![Ring im Querformat](bilder/display-querformat.png)

## Ruhezustand & Uhr

![Die Seite Ruhezustand und Uhr](bilder/web-ruhezustand.png)

- **Nach Druckende:** wie lange das Fertig-Bild stehen bleibt. Danach kommt die Uhr, oder das Display geht aus. Dieselbe Zeit gilt im Leerlauf, mindestens aber eine Minute.
- **Display immer an:** schaltet den Bildschirmschoner ab.
- **Uhr:** Zeitzone, Datumsformat, Größe und Farben. Wer mag, nimmt das Breakout-Spiel als Uhr.
- **Randleuchten:** Licht am Bildschirmrand, wenn ein Druck fertig ist. Fehlgeschlagene Drucke leuchten immer rot.

## Gerät

![Die Seite Gerät](bilder/web-geraet.png)

- **Display-Panel:** Korrekturen, falls das Bild falsch aussieht. Siehe [Probleme lösen](#probleme-lösen).
- **Lautsprecher:** Töne bei Druckende und Fehlern, auf Wunsch auch, wenn das Bett abgekühlt ist. Mit Ruhezeit für die Nacht.
- **RGB-LED:** eine Farbe für jeden Druckerstatus, dazu Effekte bei Pause, Fehler und Druckende.

## System

![Die Seite System](bilder/web-system.png)

- **WLAN:** anderes Netz, feste IP-Adresse oder ein Name im Netzwerk. Mit eingeschaltetem „.local-Name“ erreichst du das Gerät unter `http://bambubuddy.local`.
- **Online-Update:** Dein Browser fragt einmal am Tag bei GitHub nach einer neuen Version. Installiert wird nur, wenn du es startest.
- **Sicherung:** speichert deine Einstellungen als Datei. WLAN-Passwort und Cloud-Anmeldung sind nicht enthalten, der **LAN-Zugangscode schon**. Gib die Datei deshalb nicht weiter.
- **Zugriffsschutz:** legt ein Passwort für die Weboberfläche fest, siehe unten.
- **Werkseinstellungen:** löscht alles, auch WLAN, Drucker, Druckverlauf und Passwort.

### Passwort für die Weboberfläche

Ab Werk ist die Weboberfläche offen. So schützt du sie:

1. Wähle unter **System → Zugriffsschutz** bei „Zugriff“ die Option **Mit Passwort**.
2. Gib zweimal dasselbe Passwort mit 8 bis 64 Zeichen ein und tippe auf **Speichern**.

Das Passwort gilt nur für die Weboberfläche. Das Display bleibt ohne Passwort bedienbar. Nach fünf falschen Eingaben ist die Anmeldung für eine Minute gesperrt, danach bei jedem weiteren Fehler länger.

![Die Anmeldeseite](bilder/web-anmelden.png)

**Passwort vergessen?** Tippe auf der Anmeldeseite auf **Passwort vergessen?**. Das Display zeigt dann zwei Minuten lang eine Einmal-PIN, mit der du dich anmeldest und ein neues Passwort festlegst. Wer das Display sehen kann, kommt also auch ohne Passwort hinein.

Mit **Einmal-PIN am Display** gibt es kein festes Passwort: Bei jeder Anmeldung steht eine neue PIN auf dem Display.

> [!IMPORTANT]
> Die Verbindung ist unverschlüsselt. Nimm ein Passwort, das du sonst nirgends benutzt, und gib das Gerät nicht per Portfreigabe ins Internet frei. Einfache Statuswerte wie Fortschritt, Temperaturen und Druckername bleiben unter `/status` ohne Passwort lesbar.

## Probleme lösen

| Problem | Lösung |
|---|---|
| Der PC erkennt das CYD nicht | Anderes USB-Kabel nehmen, viele können nur laden. Fehlt der Treiber, den für den CH340-Chip installieren. |
| Das Aufspielen bricht ab | Baudrate 115200 wählen. Klappt „Connect“ nicht, die Taste BOOT am CYD beim Verbinden gedrückt halten. |
| Das Bild ist weiß oder wirkt wie ein Negativ | **Gerät → Farben umkehren** |
| Das Bild ist verschoben oder gestört | **Gerät → Klassisches CYD-Panel**, nur für ältere Geräte |
| Kein Ton, und die LED leuchtet dauerhaft rot | **Gerät → ESP32-32E-Nachbau** |
| Das Display bleibt schwarz | Aufschrift auf der Rückseite prüfen, es muss **ESP32-2432S028** sein. |
| Das WLAN wird nicht gefunden | Das Gerät kann nur 2,4 GHz. Bei iPhone-Hotspots „Kompatibilität maximieren“ einschalten. |
| Verbunden, aber keine Daten | Seriennummer prüfen, alles in Großbuchstaben. Bei der Cloud muss der Drucker zum angemeldeten Konto gehören. |
| Der Drucker ist per LAN immer wieder offline | Bambu-Drucker erlauben nur wenige LAN-Verbindungen gleichzeitig. Andere Programme schließen oder die Cloud nehmen. |
| Die Restzeit stimmt nicht | Sie kommt vom Drucker und ist vor allem am Anfang nur geschätzt. |
| Das Online-Update schlägt fehl | Die bisherige Version läuft weiter. Noch einmal versuchen oder die `ota.bin` unter **System → Update aus Datei** einspielen. |
| Nichts hilft mehr | Die `Full.bin` per USB neu aufspielen. Dabei gehen alle Einstellungen verloren. |

Etwas fehlt oder funktioniert nicht? Öffne ein [Issue](https://github.com/smo0601-collab/BambuBuddy/issues) und schreib dazu, welche Version und welcher Drucker es ist. Entferne vorher Seriennummern und Zugangscodes aus Bildern.
