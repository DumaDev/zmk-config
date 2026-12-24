/*
 * Minimal custom OLED screen for Corne SSD1306 128x32.
 * ZMK v0.3 / LVGL 8.
 *
 * This diagnostic revision deliberately uses labels only.
 * No image descriptors, bitmaps, canvas, or custom pixel formats.
 */
#include <zephyr/kernel.h>
#include <stdio.h>
#include <lvgl.h>
#include <zmk/display/status_screen.h>
#include <zmk/keymap.h>

#if !defined(CONFIG_ZMK_SPLIT) || defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

static lv_obj_t *layer_label;
static struct k_work_delayable refresh_work;

static void refresh_central(struct k_work *work) {
    if (layer_label == NULL) {
        return;
    }

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    const char *name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index));
    char text[24];

    if (name != NULL && name[0] != '\\0') {
        snprintf(text, sizeof(text), "LAYER %s", name);
    } else {
        snprintf(text, sizeof(text), "LAYER %u", (unsigned int)index);
    }

    lv_label_set_text(layer_label, text);
    k_work_reschedule(&refresh_work, K_MSEC(350));
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "CORNE / ZMK");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 2, 1);

    layer_label = lv_label_create(screen);
    lv_label_set_text(layer_label, "LAYER --");
    lv_obj_align(layer_label, LV_ALIGN_CENTER, 2, 0);

    lv_obj_t *footer = lv_label_create(screen);
    lv_label_set_text(footer, "RGB READY");
    lv_obj_align(footer, LV_ALIGN_BOTTOM_LEFT, 2, -1);

    k_work_init_delayable(&refresh_work, refresh_central);
    k_work_schedule(&refresh_work, K_MSEC(100));
    return screen;
}

#else

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "GENGAR");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 1);

    lv_obj_t *status = lv_label_create(screen);
    lv_label_set_text(status, "OLED TEST OK");
    lv_obj_align(status, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *footer = lv_label_create(screen);
    lv_label_set_text(footer, "CORNE ONLINE");
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, -1);

    return screen;
}

#endif
