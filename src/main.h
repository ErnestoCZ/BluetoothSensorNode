#pragma once
#include <zephyr/kernel.h>
#include "lib/gatt_ess.h"
#include "lib/bme280_mod.h"

// REVIEW(1) [Risiko]: Thread-Definition und Funktionskörper stehen im Header. Bindet eine zweite .c-Datei main.h ein, gibt es doppelte Symbole (Linker-Fehler). Besser: alles nach main.c verschieben; main.h nur für Deklarationen oder ganz weglassen.
#define SENSOR_DATA_PROCESS_STACK_SIZE 2048
#define SENSOR_DATA_PROCESS_PRIORITY 7
void sensor_data_process_handler(void);
// REVIEW(2): Startverzögerung 0 (letzter Parameter) heißt: der Thread startet schon vor main(). Das k_thread_start() in main.c ist dann wirkungslos. Für manuellen Start K_TICKS_FOREVER statt 0 eintragen. K_USER wirkt nur mit CONFIG_USERSPACE=y, hier also 0 setzen.
K_THREAD_DEFINE(sensor_data_process_thread,
    SENSOR_DATA_PROCESS_STACK_SIZE,
    sensor_data_process_handler,
    NULL,
    NULL,
    NULL,
    SENSOR_DATA_PROCESS_PRIORITY,
    K_USER,
    0);

// REVIEW(4) [Vereinfachen]: Workqueue -> Semaphor -> dieser Thread -> noch eine Work (ess_notify_work) ist viel Maschinerie für eine Messung alle 10 s (3 Threads, 3 Stacks). Einfacher: im bme280_work_handler direkt vergleichen und ess_notify() aufrufen. Sauber entkoppelt ginge es mit zbus (Branch `zbus` existiert schon).
void sensor_data_process_handler(){
    
    static struct bme280_values_t previous_sensor_data;
    struct bme280_values_t current_sensor_data;

    while(1){
    if(k_sem_take(&bme280_data_ready_sem,K_FOREVER) == 0){

        if(bme280_get_latest_data(&current_sensor_data) == 0){
            
            // REVIEW(3): Exakter double-Vergleich -> durch Messrauschen gilt praktisch jede Messung als geändert, es wird also immer gesendet. Besser die BLE-Ganzzahlen vergleichen (0,01 °C usw.) oder eine Schwelle (Hysterese) nutzen.
            if(bme280_data_has_changed(&previous_sensor_data,&current_sensor_data) == 1){
                previous_sensor_data = current_sensor_data;
                ess_notify();
            }
        }
        
    }

    }
}