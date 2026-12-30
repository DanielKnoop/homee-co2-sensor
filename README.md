# CO₂-Sensor für homee

[![CI](https://github.com/DanielKnoop/homee-co2-sensor/actions/workflows/ci.yml/badge.svg)](https://github.com/DanielKnoop/homee-co2-sensor/actions/workflows/ci.yml)

Ein MH-Z19B liefert CO₂ in ppm und die interne Sensortemperatur in °C.
Der Mikrocontroller stellt beide Werte mit
[homee-api-esp32](https://registry.platformio.org/libraries/danielknoop/homee-api-esp32)
als virtuellen homee bereit. Die interne Temperatur ist ein Hilfswert
und kann von der Raumtemperatur abweichen.

## Anschlüsse

![Schaltplan: Vin an 5 V, GND an GND, TX des Sensors an D2, RX des Sensors an D1](docs/verdrahtung.svg)

Der Plan zeigt die Signale, nicht die Lage der Pins. Maßgeblich ist die
Beschriftung von Sensor und Board. TX und RX werden gekreuzt. Vor dem
Verdrahten das Board vom USB-Anschluss trennen.

| PlatformIO-Umgebung | Board | Sensor TX → Board RX | Sensor RX ← Board TX | Schnittstelle |
|---|---|---|---|---|
| `nodemcuv2` | NodeMCU ESP8266 | D2 / GPIO 4 | D1 / GPIO 5 | SoftwareSerial |
| `wemos_d1_mini32` | WEMOS D1 mini ESP32 | D2 / GPIO 21 | D1 / GPIO 22 | UART2 |

Der Sensor braucht 4,5 bis 5,5 V an Vin, der 3,3-V-Ausgang des Boards reicht
nicht aus. Beim NodeMCU heißt der 5-V-Pin je nach Ausführung VIN oder VU. Im
Zweifel vor dem Anschließen nachmessen. Die Datenleitungen arbeiten mit 3,3 V
und werden direkt verbunden. Sensor und Board benötigen eine gemeinsame Masse.
Weitere Angaben stehen im [MH-Z19B-Datenblatt von Winsen](https://www.winsen-sensor.com/d/files/infrared-gas-sensor/ndir-co2-sensor/mh-z19b-co2-manual%28ver1_6%29.pdf).
Die UART läuft mit 9600 Baud und 8N1. Das Beispiel ist für die Variante
bis 5000 ppm ausgelegt. Für einen anderen Messbereich `maxPpm` in
[include/mhz19b.hpp](include/mhz19b.hpp) anpassen. Das ändert die Prüfung
und Anzeige, der Messbereich des Sensors selbst bleibt unverändert.

## Bibliothek über PlatformIO

Das Beispiel bezieht homee-api-esp32 als Paket aus der
[PlatformIO Registry](https://registry.platformio.org/libraries/danielknoop/homee-api-esp32).
Der Eintrag steht bereits in der [platformio.ini](platformio.ini):

```ini
lib_deps =
    danielknoop/homee-api-esp32@0.5.0
```

Beim ersten Build lädt PlatformIO die Bibliothek und die passenden
Abhängigkeiten für ESP32 oder ESP8266 automatisch. Ein manueller Download ist
nicht nötig. Für ein eigenes Projekt denselben Eintrag in die Umgebung des
Boards übernehmen und im Code `#include <virtualHomee.hpp>` verwenden.

Die Version ist fest eingetragen, damit Builds reproduzierbar bleiben. Für ein
Update die Versionsnummer in der `platformio.ini` ändern und neu bauen. Mit
`@^0.5.0` installiert PlatformIO auch neuere kompatible Versionen.

## Inbetriebnahme

1. PlatformIO installieren. Bei der ersten Einrichtung `wlan.ini.example` nach
   `wlan.ini` kopieren. Eine vorhandene Datei weiterverwenden.
2. In `wlan.ini` SSID und Passwort eintragen. Anführungszeichen und
   Escape-Zeichen der Vorlage beibehalten. Die Datei wird von Git ignoriert.
   Lokal gebaute Firmware enthält die Zugangsdaten und sollte privat bleiben.
3. Das Board auswählen und die Firmware bauen. Beispiel für den NodeMCU:

   ```sh
   pio run -e nodemcuv2
   pio run -e nodemcuv2 -t upload
   pio device monitor -b 115200
   ```

   Für ESP32 in beiden Build-Befehlen `wemos_d1_mini32` verwenden.
4. Nach drei Minuten Aufwärmzeit und der ersten gültigen Messung erscheint
   bei bestehender WLAN-Verbindung die IP-Adresse im seriellen Monitor.
   Den virtuellen homee über homee-in-homee im gleichen Netz hinzufügen.

## Verhalten und Fehlersuche

- Ohne WLAN-Konfiguration kompiliert das Projekt und gibt einen Hinweis
  am seriellen Monitor aus. Die CI-Artefakte enthalten keine Zugangsdaten.
- Der Sensor wird einmal pro Minute abgefragt. Stimmen Kennung, Länge,
  Prüfsumme oder CO₂-Bereich nicht, wartet der Empfänger bis zu zwei Sekunden
  auf eine gültige Antwort. Bei einem Timeout bleibt der letzte gültige Wert
  stehen. Bei wiederholten Fehlern TX, RX und Versorgung prüfen.
- Bei WLAN-Verlust wird der virtuelle homee gestoppt. Die Messung läuft weiter.
  Bei wiederhergestellter Verbindung startet der Dienst erneut.
- Node-ID 10, Profil 3002 und die Reihenfolge der beiden Attribute bleiben erhalten.
  Der ESP32 verwendet jetzt den Hardware-UART statt EspSoftwareSerial.

## Entwicklung ohne Hardware

```sh
pio test -e native
python3 -m unittest discover -s tools
pio run
```

Die Host-Tests prüfen die Dekodierung, beschädigte und unvollständige
Antworten, Zeitüberschreitungen und den Überlauf von `millis()`.
Die [CI](https://github.com/DanielKnoop/homee-co2-sensor/actions) baut beide
Boards mit dem [gemeinsamen Workflow](https://github.com/DanielKnoop/ci-workflows)
und prüft den Code mit Cppcheck. Dependabot prüft GitHub Actions wöchentlich.
Mittwochs prüft ein eigener Workflow die neueste Version von
homee-api-esp32 in der PlatformIO Registry und schlägt neue Versionen per Pull Request vor.

## Lizenz

Der eigene Projektcode steht unter der [MIT-Lizenz](LICENSE).
Eingebundene Abhängigkeiten und deren Lizenzhinweise bleiben davon unberührt.
