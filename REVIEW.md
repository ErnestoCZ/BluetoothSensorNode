# Code-Review (2026-11-22)

Alle Stellen sind im Code als `REVIEW(n)` markiert (`git grep -n REVIEW`). Reihenfolge = Empfehlung zum Abarbeiten.

## 1. Echte Fehler (zuerst beheben)
| Nr. | Datei | Problem |
|---|---|---|
| 16 | `src/lib/gatt_ess.c` | Temperatur als `uint16_t` statt `int16_t` → Minusgrade kaputt |
| 17 | `src/lib/gatt_ess.c` | Druck `* 1000` statt `* 10000` → Wert 10x zu klein (Einheit 0,1 Pa) |
| 23 | `src/lib/gap.c` | `connected_cb`: kein `return` bei Fehler → Slot bleibt belegt |
| 24 | `src/lib/gap.c` | `disconnected_cb`: `return` überspringt Advertising-Neustart |

## 2. Robustheit
1, 2 (Thread im Header, Start vor `main`), 3 (double-Vergleich → sendet immer), 6 (Init-Reihenfolge), 10, 12 (0-Werte vor erster Messung), 14, 19 (feste Attribut-Indizes), 26, 29 (Fehlercodes gehen verloren).

## 3. Vereinfachen
4 (3 Threads für eine Messung alle 10 s → direkt im Work-Handler oder zbus), 15, 18 (Umrechnung einmal als Funktion), 21, 22, 25 (Advertising im `recycled`-Callback neu starten).

## 4. Strom und Konfiguration
11 (BME280 Forced Mode), 31 (Log-Level für Release), 32, 33, 36.

## 5. Kleinkram und Aufräumen
5, 7, 8 (`static`), 9, 27, 28 (clang-format), 30 (Entprellung), 34, 35, 37 (docker-compose), 38 (Unit-Tests im CI).

Außerdem: Remote-Branches `master`, `tmp`, `test`, `oledtest` wirken verwaist. Prüfen und löschen, was nicht mehr gebraucht wird.

Hinweis: Review rein durch Lesen, nicht auf Hardware getestet. Zu 14 die „Wert unbekannt“-Codes in der GATT Specification Supplement nachprüfen.
