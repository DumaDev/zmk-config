/*
 * Custom split OLED UI for the Corne (SSD1306, 128x32), ZMK v0.3 / LVGL 8.
 * Left / central half: active layer and keyboard status.
 * Right / peripheral half: a small Gengar made from native LVGL objects.
 * No bitmap descriptors or custom pixel formats are used.
 */
#include <zephyr/kernel.h>
#include <stdbool.h>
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

    if (name != NULL && name[0] != '\0') {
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
    lv_label_set_text(title, "CORNE // ZMK");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 2, 0);

    layer_label = lv_label_create(screen);
    lv_label_set_text(layer_label, "LAYER --");
    lv_obj_align(layer_label, LV_ALIGN_CENTER, 2, 0);

    lv_obj_t *footer = lv_label_create(screen);
    lv_label_set_text(footer, "RGB READY");
    lv_obj_align(footer, LV_ALIGN_BOTTOM_LEFT, 2, 0);

    k_work_init_delayable(&refresh_work, refresh_central);
    k_work_schedule(&refresh_work, K_MSEC(100));
    return screen;
}

#else

static lv_obj_t *gengar_left_eye;
static lv_obj_t *gengar_right_eye;
static bool gengar_eyes_open = true;

static void make_white_shape(lv_obj_t *obj, lv_coord_t radius) {
    lv_obj_set_style_bg_color(obj, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(obj, radius, LV_PART_MAIN);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static void make_black_shape(lv_obj_t *obj, lv_coord_t radius) {
    lv_obj_set_style_bg_color(obj, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(obj, radius, LV_PART_MAIN);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static void animate_gengar(lv_timer_t *timer) {
    gengar_eyes_open = !gengar_eyes_open;
    if (gengar_left_eye != NULL) {
        if (gengar_eyes_open) {
            lv_obj_set_size(gengar_left_eye, 5, 7);
            lv_obj_set_size(gengar_right_eye, 5, 7);
        } else {
            lv_obj_set_size(gengar_left_eye, 7, 2);
            lv_obj_set_size(gengar_right_eye, 7, 2);
        }
    }
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "GENGAR");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 2, 0);

    lv_obj_t *footer = lv_label_create(screen);
    lv_label_set_text(footer, "CORNE // ONLINE");
    lv_obj_align(footer, LV_ALIGN_BOTTOM_LEFT, 2, 0);

    /* Compact ghost silhouette on the right side of the 128x32 display. */
    lv_obj_t *body = lv_obj_create(screen);
    lv_obj_set_size(body, 27, 22);
    lv_obj_align(body, LV_ALIGN_RIGHT_MID, -4, 2);
    make_white_shape(body, 11);

    lv_obj_t *left_spike = lv_obj_create(screen);
    lv_obj_set_size(left_spike, 11, 11);
    lv_obj_align_to(left_spike, body, LV_ALIGN_TOP_LEFT, 1, -5);
    make_white_shape(left_spike, 5);

    lv_obj_t *right_spike = lv_obj_create(screen);
    lv_obj_set_size(right_spike, 11, 11);
    lv_obj_align_to(right_spike, body, LV_ALIGN_TOP_RIGHT, -1, -5);
    make_white_shape(right_spike, 5);

    gengar_left_eye = lv_obj_create(screen);
    lv_obj_set_size(gengar_left_eye, 5, 7);
    lv_obj_align_to(gengar_left_eye, body, LV_ALIGN_TOP_LEFT, 6, 7);
    make_black_shape(gengar_left_eye, 3);

    gengar_right_eye = lv_obj_create(screen);
    lv_obj_set_size(gengar_right_eye, 5, 7);
    lv_obj_align_to(gengar_right_eye, body, LV_ALIGN_TOP_RIGHT, -6, 7);
    make_black_shape(gengar_right_eye, 3);

    lv_obj_t *mouth = lv_obj_create(screen);
    lv_obj_set_size(mouth, 12, 2);
    lv_obj_align_to(mouth, body, LV_ALIGN_BOTTOM_MID, 0, -5);
    make_black_shape(mouth, 1);

    lv_timer_create(animate_gengar, 700, NULL);
    return screen;
}

#endif
