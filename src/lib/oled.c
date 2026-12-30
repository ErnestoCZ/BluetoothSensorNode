#include "oled.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <lvgl.h>

const struct device *disp = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

int init_display(void){
    if(!device_is_ready(disp)){
        return -ENODEV;
    }
lv_obj_t *scr = lv_screen_active();
lv_obj_set_style_bg_color(scr, lv_color_black(), LV_PART_MAIN);   /* dunkel */
lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);

lv_obj_t *label = lv_label_create(scr);
lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN); /* leuchtet */
lv_obj_align(label, LV_ALIGN_CENTER,0,0);
lv_label_set_text(label, "Starting...");

lv_refr_now(NULL);

    return 0;
}

void set_centered_text(const char* message){

    lv_obj_t *scr = lv_screen_active();
    lv_obj_t *label = lv_obj_get_child_by_type(scr,0,&lv_label_class);

    if(label != NULL){
        lv_label_set_text_fmt(label, "%s", message);
    }

    lv_refr_now(NULL);

}