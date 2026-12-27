# CO₂-Sensor für homee

[![CI](https://github.com/DanielKnoop/homee-co2-sensor/actions/workflows/ci.yml/badge.svg)](https://github.com/DanielKnoop/homee-co2-sensor/actions/workflows/ci.yml)

Ein MH-Z19B liefert CO₂ in ppm und die interne Sensortemperatur in °C.
Der Mikrocontroller stellt beide Werte mit
[homee-api-esp32](https://github.com/DanielKnoop/homee-api-esp32/releases)
als virtuellen homee bereit. Die interne Temperatur ist ein Hilfswert
und kann von der Raumtemperatur abweichen.

## Anschlüsse

Die Pinbelegung entspricht dem bisherigen Beispiel. TX und RX werden gekreuzt.

| PlatformIO-Umgebung | Board | Sensor TX → Board RX | Sensor RX ← Board TX | Schnittstelle |
|---|---|---|---|---|
| `nodemcuv2` | NodeMCU ESP8266 | D2 / GPIO 4 | D1 / GPIO 5 | SoftwareSerial |
| `wemos_d1_mini32` | WEMOS D1 mini ESP32 | D2 / GPIO 21 | D1 / GPIO 22 | UART2 |

Sensor und Board benötigen eine gemeinsame Masse. Die Versorgung und die
UART-Pegel richten sich nach dem [MH-Z19B-Datenblatt von Winsen](https://www.winsen-sensor.com/d/files/infrared-gas-sensor/ndir-co2-sensor/mh-z19b-co2-manual%28ver1_6%29.pdf).
Die UART läuft mit 9600 Baud und 8N1. Das Beispiel ist für die Variante
bis 5000 ppm ausgelegt. Für einen anderen Messbereich `maxPpm` in
[include/mhz19b.hpp](include/mhz19b.hpp) anpassen. Das ändert die Prüfung
und Anzeige, der Messbereich des Sensors selbst bleibt unverändert.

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
Mittwochs prüft ein eigener Workflow das neueste stabile GitHub-Release von
homee-api-esp32 und schlägt neue Versionen per Pull Request vor.

## Lizenz

Der eigene Projektcode steht unter der [MIT-Lizenz](LICENSE).
Eingebundene Abhängigkeiten und deren Lizenzhinweise bleiben davon unberührt.
