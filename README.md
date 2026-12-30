# BLE BME280 Sensor Node (nRF5340 & Zephyr)

[![Build](https://github.com/ErnestoCZ/BluetoothSensorNode/actions/workflows/build.yml/badge.svg)](https://github.com/ErnestoCZ/BluetoothSensorNode/actions/workflows/build.yml)

Bluetooth-Low-Energy-Sensorknoten auf Basis des **nRF5340 DK**. Die Firmware liest Temperatur, Luftfeuchtigkeit und Luftdruck eines **BME280** über I2C aus und stellt die Werte über den standardisierten **Environmental Sensing Service (ESS)** bereit.

## Funktionen

- Messung alle 10 Sekunden
- Werte per BLE lesen oder als Notification abonnieren
- Bis zu 5 gleichzeitige Verbindungen, nach jeder neuen Verbindung läuft das Advertising weiter, solange Plätze frei sind
- Advertising startet automatisch nach dem Einschalten und lässt sich per Taster starten und stoppen
- Compile-Check per GitHub Actions bei jedem Pull Request und Push auf `main`

## Tech Stack

- **Board:** Nordic nRF5340 DK (`nrf5340dk/nrf5340/cpuapp/ns`)
- **SDK:** nRF Connect SDK (NCS) v3.4.2 mit Zephyr RTOS (Version aus der CI)
- **Bluetooth:** Host auf dem Application Core, SoftDevice Controller auf dem Network Core (`ipc_radio` über Sysbuild)

## GATT-Service

Gerätename: `NRF5340Dev`

| Merkmal | UUID | Datentyp | Einheit laut Standard | Zugriff |
| :--- | :--- | :--- | :--- | :--- |
| **Service (ESS)** | `0x181A` | - | - | - |
| **Temperatur** | `0x2A6E` | sint16 | 0,01 °C | Read, Notify |
| **Luftfeuchtigkeit** | `0x2A6F` | uint16 | 0,01 % | Read, Notify |
| **Luftdruck** | `0x2A6D` | uint32 | 0,1 Pa | Read, Notify |

Der Luftdruck weicht derzeit vom Standard ab, siehe [Bekannte Probleme](#bekannte-probleme).

## Hardware

Die Belegung steht in `nrf5340dk_nrf5340_cpuapp_ns.overlay`.

**BME280** (I2C-Adresse `0x77`, `i2c2`, 100 kbit/s):

| BME280 | nRF5340 DK | Qwiic-Kabel |
| :--- | :--- | :--- |
| VCC | 3,3 V | Rot |
| GND | GND | Schwarz |
| SCL | P1.04 | Gelb |
| SDA | P1.05 | Blau |

**Taster und LEDs:**

| Element | Pin | Funktion |
| :--- | :--- | :--- |
| `button0` | P0.23 | Advertising starten |
| `button1` | P0.24 | Advertising stoppen |
| `led0` | P0.28 | Leuchtet, sobald die Firmware die LEDs initialisiert hat |
| `led1` | P0.29 | Für den Advertising-Status vorgesehen, noch ohne Funktion |
| `led2` | P0.30 | Für den Verbindungsstatus vorgesehen, noch ohne Funktion |

## Bauen und Flashen

Voraussetzung ist ein installiertes nRF Connect SDK samt Toolchain.

**VS Code:** Ordner mit der nRF-Connect-Erweiterung öffnen, Build-Konfiguration für `nrf5340dk/nrf5340/cpuapp/ns` mit Sysbuild anlegen, bauen und flashen.

**Kommandozeile** (im Terminal der NCS-Toolchain):

```bash
west build -p always -b nrf5340dk/nrf5340/cpuapp/ns --sysbuild
west flash
```

Zum Testen eignet sich zum Beispiel die App nRF Connect for Mobile: nach `NRF5340Dev` suchen, verbinden und den Environmental Sensing Service öffnen.

## Projektstruktur

| Pfad | Inhalt |
| :--- | :--- |
| `src/main.c`, `src/main.h` | Initialisierung, Thread für die Sensordaten |
| `src/lib/bme280_mod.*` | Zyklische Messung mit dem BME280 |
| `src/lib/gatt_ess.*` | GATT-Service und Notifications |
| `src/lib/gap.*` | Advertising und Verbindungen |
| `src/lib/gpios.*` | Taster und LEDs |
| `prj.conf` | Konfiguration des Application Core |
| `sysbuild.conf`, `sysbuild/ipc_radio.conf` | Konfiguration des Network Core |
| `artifacts/` | Aufzeichnung der I2C-Kommunikation mit dem BME280 (sigrok/PulseView) |
| `docker-compose.yml`, `.env.example` | Entwurf für die Datensammlung (siehe unten) |

API-Dokumentation erzeugen: `doxygen Doxyfile`, danach `html/index.html` öffnen.

## Datensammlung (Entwurf, ungetestet)

`docker-compose.yml` beschreibt PostgreSQL, Grafana und pgAdmin. Zugangsdaten kommen aus einer `.env` (Vorlage: `.env.example`). Es fehlen noch die Übertragung der BLE-Daten in die Datenbank und die eingebundene Datei `pgadmin/servers.json`.

## Bekannte Probleme

- **Luftdruck:** Der Wert wird in 1 Pa statt in 0,1 Pa gesendet, Standard-Clients zeigen ihn daher 10-mal zu klein an.
- **Minusgrade:** Die Temperatur wird im Code über `uint16_t` umgewandelt, negative Werte sind dadurch nicht zuverlässig.
- **Advertising:** Waren alle 5 Plätze belegt, startet das Advertising nach einer Trennung nicht von selbst neu. Abhilfe: `button0` drücken.
- **Verbindungsfehler:** Ein fehlgeschlagener Verbindungsaufbau kann einen Verbindungsplatz belegen.

Weitere Punkte stehen in der [Review-Übersicht](https://github.com/ErnestoCZ/BluetoothSensorNode/blob/review/REVIEW.md) auf dem Branch `review`.

## In Entwicklung

- Anzeige der Werte auf einem SSD1306-OLED (128×32), Branch `feature/oled`
