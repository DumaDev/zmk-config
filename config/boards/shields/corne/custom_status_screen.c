/*
 * Corne split OLED UI for ZMK v0.3 / LVGL 8.
 * Central: low-allocation engineering panel for 128x32 SSD1306.
 * Peripheral: animated monochrome Gengar sprite.
 */
#include <zephyr/kernel.h>
#include <stdio.h>
#include <lvgl.h>
#include <zmk/display/status_screen.h>
#include <zmk/keymap.h>
#include <zmk/endpoints.h>
#include "gengar_frames.h"

#if !defined(CONFIG_ZMK_SPLIT) || defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

static lv_obj_t *panel_label;
static struct k_work_delayable refresh_work;

static void refresh_central(struct k_work *work) {
    if (panel_label == NULL) {
        return;
    }

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    const char *name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index));
    const char *layer = (name != NULL && name[0] != '\0') ? name : "UNKNOWN";

    struct zmk_endpoint_instance endpoint = zmk_endpoints_selected();
    const char *link = endpoint.transport == ZMK_TRANSPORT_BLE ? "BT" : "USB";

    char panel_text[96];
    snprintf(panel_text, sizeof(panel_text),
             "+--[IC]--+ CORNE\n"
             "ENGINEERING / ZMK\n"
             "KEY: %s\n"
             "LINK: %s   RGB: ON",
             layer, link);
    lv_label_set_text(panel_label, panel_text);

    k_work_reschedule(&refresh_work, K_MSEC(500));
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(screen, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_TRANSP, LV_PART_MAIN);

    /* One label avoids the object/style allocation pressure of the previous panel. */
    panel_label = lv_label_create(screen);
    lv_obj_set_style_text_font(panel_label, &lv_font_unscii_8, LV_PART_MAIN);
    lv_obj_set_style_text_color(panel_label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_line_space(panel_label, 0, LV_PART_MAIN);
    lv_obj_set_width(panel_label, 128);
    lv_label_set_long_mode(panel_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_pos(panel_label, 0, 0);
    lv_label_set_text(panel_label,
                      "+--[IC]--+ CORNE\n"
                      "ENGINEERING / ZMK\n"
                      "KEY: DEFAULT\n"
                      "LINK: USB   RGB: ON");

    k_work_init_delayable(&refresh_work, refresh_central);
    k_work_schedule(&refresh_work, K_MSEC(100));
    return screen;
}

#else

static lv_obj_t *gengar_image;
static uint8_t gengar_frame_index;

static void animate_gengar(lv_timer_t *timer) {
    gengar_frame_index = (gengar_frame_index + 1) % GENGAR_FRAME_COUNT;
    lv_img_set_src(gengar_image, &gengar_frames[gengar_frame_index]);
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(screen, 0, LV_PART_MAIN);

    gengar_image = lv_img_create(screen);
    lv_img_set_src(gengar_image, &gengar_frames[0]);
    lv_obj_set_style_img_recolor(gengar_image, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_img_recolor_opa(gengar_image, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_center(gengar_image);

    lv_timer_create(animate_gengar, 120, NULL);
    return screen;
}

#endif
