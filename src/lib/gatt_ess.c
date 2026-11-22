#include "gatt_ess.h"
#include "bme280_mod.h"
#include <zephyr/logging/log.h>
// REVIEW(14): Diese Platzhalter kommen nie zum Einsatz, weil bme280_get_latest_data() nur bei NULL-Zeiger fehlschlägt. Die GATT-Spezifikation definiert eigene "Wert unbekannt"-Kennungen (Temperatur meines Wissens 0x8000, nicht UINT16_MAX; bitte in der GSS prüfen). Zusammen mit REVIEW(12) nutzen.
static const int16_t fake_temp = UINT16_MAX;
static const uint16_t fake_humidity = UINT16_MAX;
static const uint32_t fake_pressure = UINT32_MAX;
// REVIEW(15): Die Flags schreibt der BT-Thread, lesen tut die System-Workqueue. Einfacher und ohne Flags: direkt vor dem Senden bt_gatt_is_subscribed(conn, attr, BT_GATT_CCC_NOTIFY) abfragen, oder bt_gatt_notify einfach aufrufen (sendet nur an Abonnenten).
static bool temperature_ccc_notify = false;
static bool humidity_ccc_notify = false;
static bool pressure_ccc_notify = false;

static void ess_notify_temperature(void);
static void ess_notify_humidity(void);
static void ess_notify_pressure(void);
static void ess_notify_work_handler(struct k_work* work){
    ess_notify_temperature();
    ess_notify_humidity();
    ess_notify_pressure();
};
K_WORK_DEFINE(ess_notify_work,ess_notify_work_handler);

LOG_MODULE_REGISTER(GATT_ESS);
/**
 * @brief init for the corresponding gatt service ESS
 * 
 */
static void ess_temperature_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value){
    temperature_ccc_notify = (value == BT_GATT_CCC_NOTIFY) ? true : false;
    LOG_DBG("ESS_TEMPERATURE_CCC_CHANGED : %d ", value);
};
static void ess_humidity_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value){
    humidity_ccc_notify = (value == BT_GATT_CCC_NOTIFY) ? true : false;
    LOG_DBG("ESS_HUMIDITY_CCC_CHANGED");
};
static void ess_pressure_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value){
    pressure_ccc_notify = (value == BT_GATT_CCC_NOTIFY) ? true : false;
    LOG_DBG("ESS_PRESSURE_CCC_CHANGED");
};
// REVIEW(18) [Doppelcode]: Die Umrechnung steht in Read-Callback und Notify doppelt, und das dreimal fast gleich. Besser je eine kleine Funktion, z.B. `static int16_t ble_temperature(double c)`, an beiden Stellen nutzen. Dann sitzen Fehler wie REVIEW(16/17) nur an einer Stelle und sind per Unit-Test prüfbar.
static ssize_t bt_temp_read_callback(struct bt_conn *conn,
					    const struct bt_gatt_attr *attr,
					    void *buf, uint16_t len,
					    uint16_t offset){
                            struct bme280_values_t data;
                            static int16_t ble_temperature;
                            ble_temperature = (bme280_get_latest_data(&data) == 0) ?
                                               // REVIEW(16) [FEHLER]: Cast auf uint16_t, obwohl Temperatur vorzeichenbehaftet ist (sint16). Bei Minusgraden ist negativer double -> unsigned undefiniertes Verhalten. Richtig: (int16_t)(data.temperature * 100). Gleicher Fehler in ess_notify_temperature().
                                               (uint16_t)(data.temperature * 100) :
                                               fake_temp;
                            return bt_gatt_attr_read(conn,attr,buf,len,offset,&ble_temperature,sizeof(ble_temperature));
                        };
static ssize_t bt_humidity_read_callback(struct bt_conn *conn,
					    const struct bt_gatt_attr *attr,
					    void *buf, uint16_t len,
					    uint16_t offset){
                            struct bme280_values_t data;
                            static uint16_t ble_humidity;
                            ble_humidity = (bme280_get_latest_data(&data) == 0) ? 
                                            (uint16_t)(data.humidity * 100) :
                                            fake_humidity;
                            return bt_gatt_attr_read(conn,attr,buf,len,offset,&ble_humidity,sizeof(ble_humidity));
                        };
static ssize_t bt_pressure_read_callback(struct bt_conn *conn,
					    const struct bt_gatt_attr *attr,
					    void *buf, uint16_t len,
					    uint16_t offset){
                            struct bme280_values_t data;
                            static uint32_t ble_pressure;
                            ble_pressure = (bme280_get_latest_data(&data) == 0) ?
                                            // REVIEW(17) [FEHLER]: ESS-Druck (0x2A6D) hat die Einheit 0,1 Pa (steht auch im README). Zephyr liefert kPa, kPa * 1000 = Pa, der Wert ist also 10x zu klein. Richtig: * 10000. Gleicher Fehler in ess_notify_pressure().
                                            (uint32_t)(data.pressure * 1000) :
                                            fake_pressure;
                            return bt_gatt_attr_read(conn,attr,buf,len,offset,&ble_pressure,sizeof(ble_pressure));
                        };
BT_GATT_SERVICE_DEFINE(
    ess_service,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_ESS),
    BT_GATT_CHARACTERISTIC(
        BT_UUID_TEMPERATURE, 
        BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
        BT_GATT_PERM_READ,
        bt_temp_read_callback,//READ Callback
        NULL,//WRITE Callback
        NULL //USERDATA
    ),
    BT_GATT_CCC(ess_temperature_ccc_cfg_changed,
        BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
    BT_GATT_CHARACTERISTIC(
        BT_UUID_HUMIDITY,
        BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
        BT_GATT_PERM_READ,
        bt_humidity_read_callback,
        NULL,
        NULL
    ),
    BT_GATT_CCC(ess_humidity_ccc_cfg_changed,
        BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
    BT_GATT_CHARACTERISTIC(
        BT_UUID_PRESSURE,
        BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
        BT_GATT_PERM_READ,
        bt_pressure_read_callback,
        NULL,
        NULL
    ),
    BT_GATT_CCC(ess_pressure_ccc_cfg_changed,
        BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);
void ess_notify_temperature(void){
    if(temperature_ccc_notify){
        struct bme280_values_t data;
        if(bme280_get_latest_data(&data) == 0){
            // REVIEW(16): int16_t statt uint16_t (siehe oben).
            uint16_t ble_temperature = (uint16_t)(data.temperature * 100);
            // REVIEW(19): Feste Indizes attrs[2], [5], [8] brechen, sobald ein Attribut dazukommt (z.B. ein Deskriptor). Besser benannte Konstanten oder bt_gatt_find_by_uuid(). Außerdem Rückgabe von bt_gatt_notify() (z.B. -ENOMEM) loggen.
            bt_gatt_notify(NULL,&ess_service.attrs[2],&ble_temperature, sizeof(ble_temperature));
        }
    }
};
void ess_notify_humidity(void){
    if(humidity_ccc_notify){
        struct bme280_values_t data;
        if(bme280_get_latest_data(&data) == 0){
            uint16_t ble_humidity = (uint16_t)(data.humidity * 100);
            bt_gatt_notify(NULL,&ess_service.attrs[5],&ble_humidity, sizeof(ble_humidity));
        }
    }
};
void ess_notify_pressure(void){
    if(pressure_ccc_notify){
        struct bme280_values_t data;
        if(bme280_get_latest_data(&data) == 0){
            // REVIEW(17): * 10000 statt * 1000 (siehe oben).
            uint32_t ble_pressure = (uint32_t)(data.pressure * 1000);
            bt_gatt_notify(NULL,&ess_service.attrs[8],&ble_pressure, sizeof(ble_pressure));
        }
    }
};

void ess_notify(void){
    k_work_submit(&ess_notify_work);
}
// REVIEW(5): siehe main.c.
void init_gatt_ess(void){
    LOG_INF("ESS Service: %d attributes", ess_service.attr_count);
};