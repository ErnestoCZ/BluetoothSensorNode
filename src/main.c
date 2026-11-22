#include <zephyr/kernel.h>
#include "main.h"
#include <zephyr/logging/log.h>
#include "lib/gatt_ess.h"
#include "lib/gap.h"
#include "lib/gpios.h"
#include "lib/bme280_mod.h"

LOG_MODULE_REGISTER(MAIN);


// REVIEW(7) [Stil]: Namen mischen camelCase (checkInitStatus, init_LEDS) und snake_case. Zephyr nutzt durchgehend snake_case.
static void checkInitStatus(int error, const char* message){
    // const char prefix[] = (error == 0) ? "Success": "Failed"; 
    if(!error){
        LOG_INF("Success (code %d) init :  %s",error,message);
    }else{
        LOG_ERR("Failure (code %d) init :  %s",error,message);
    }
}

int main(void)
{
LOG_INF("App started...");
    int ret;
    ret = bt_enable(NULL);
    checkInitStatus(ret,"bt_enable()");
    if(ret) return -1;

    ret = init_gap();
    checkInitStatus(ret,"init_gap()");
    if(ret) return -1;
    
    // REVIEW(5): init_gatt_ess() loggt nur (der Service ist per BT_GATT_SERVICE_DEFINE statisch). Entweder entfernen oder wie die anderen init-Funktionen einen Rückgabewert geben.
    init_gatt_ess();

    ret = init_gpios();
    checkInitStatus(ret,"init_gpios()");
    if(ret) return -1;
    
    // REVIEW(6) [Reihenfolge]: Fehlt der BME280, bricht main ab, obwohl BT schon läuft, und es wird nie advertised. Entweder Sensor vor bt_enable() prüfen oder ohne Sensor trotzdem advertisen und "unbekannt" senden (siehe REVIEW 12).
    ret = bme280_mod_init();
    checkInitStatus(ret,"bme280_mod_init()");
    if(ret) return -1;
    
    bme280_mod_start();
    k_thread_start(sensor_data_process_thread);
    
    start_adv();

    return 0;
}
