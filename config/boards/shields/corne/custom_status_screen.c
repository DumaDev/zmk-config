/*
 * Corne split OLED UI for ZMK v0.3 / LVGL 8.
 * Central: compact engineering instrument panel.
 * Peripheral: animated monochrome Gengar sprite from the user's GIF.
 */
#include <zephyr/kernel.h>
#include <stdio.h>
#include <lvgl.h>
#include <zmk/display/status_screen.h>
#include <zmk/keymap.h>
#include <zmk/endpoints.h>
#include "gengar_frames.h"

#if !defined(CONFIG_ZMK_SPLIT) || defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

static lv_obj_t *layer_label;
static lv_obj_t *output_label;
static struct k_work_delayable refresh_work;

static void make_logo(lv_obj_t *screen) {
    lv_obj_t *chip = lv_obj_create(screen);
    lv_obj_set_size(chip, 17, 19);
    lv_obj_set_pos(chip, 4, 6);
    lv_obj_set_style_radius(chip, 2, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(chip, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(chip, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(chip, lv_color_white(), LV_PART_MAIN);
    lv_obj_clear_flag(chip, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *core = lv_obj_create(screen);
    lv_obj_set_size(core, 7, 7);
    lv_obj_set_pos(core, 9, 12);
    lv_obj_set_style_radius(core, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(core, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(core, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(core, lv_color_white(), LV_PART_MAIN);
    lv_obj_clear_flag(core, LV_OBJ_FLAG_SCROLLABLE);

    /* Four pairs of chip pins form a compact engineering/circuit emblem. */
    for (int i = 0; i < 3; i++) {
        lv_obj_t *pin_l = lv_obj_create(screen);
        lv_obj_set_size(pin_l, 4, 1);
        lv_obj_set_pos(pin_l, 0, 9 + (i * 6));
        lv_obj_set_style_bg_color(pin_l, lv_color_white(), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(pin_l, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_width(pin_l, 0, LV_PART_MAIN);
        lv_obj_clear_flag(pin_l, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t *pin_r = lv_obj_create(screen);
        lv_obj_set_size(pin_r, 4, 1);
        lv_obj_set_pos(pin_r, 21, 9 + (i * 6));
        lv_obj_set_style_bg_color(pin_r, lv_color_white(), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(pin_r, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_width(pin_r, 0, LV_PART_MAIN);
        lv_obj_clear_flag(pin_r, LV_OBJ_FLAG_SCROLLABLE);
    }
}

static void refresh_central(struct k_work *work) {
    if (layer_label == NULL || output_label == NULL) {
        return;
    }

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    const char *name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index));
    char layer_text[20];

    if (name != NULL && name[0] != '\0') {
        snprintf(layer_text, sizeof(layer_text), "KEY  %s", name);
    } else {
        snprintf(layer_text, sizeof(layer_text), "KEY  %u", (unsigned int)index);
    }
    lv_label_set_text(layer_label, layer_text);

    struct zmk_endpoint_instance endpoint = zmk_endpoints_selected();
    lv_label_set_text(output_label,
                      endpoint.transport == ZMK_TRANSPORT_BLE ? "LINK  BT" : "LINK  USB");

    k_work_reschedule(&refresh_work, K_MSEC(500));
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(screen, 0, LV_PART_MAIN);

    make_logo(screen);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "ENGINEERING");
    lv_obj_set_pos(title, 28, 2);

    lv_obj_t *subtitle = lv_label_create(screen);
    lv_label_set_text(subtitle, "CORNE // SYSTEM");
    lv_obj_set_pos(subtitle, 28, 10);

    lv_obj_t *divider = lv_obj_create(screen);
    lv_obj_set_size(divider, 96, 1);
    lv_obj_set_pos(divider, 28, 19);
    lv_obj_set_style_bg_color(divider, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(divider, 0, LV_PART_MAIN);
    lv_obj_clear_flag(divider, LV_OBJ_FLAG_SCROLLABLE);

    layer_label = lv_label_create(screen);
    lv_label_set_text(layer_label, "KEY  DEFAULT");
    lv_obj_set_pos(layer_label, 28, 21);

    output_label = lv_label_create(screen);
    lv_label_set_text(output_label, "LINK  USB");
    lv_obj_set_pos(output_label, 82, 21);

    lv_obj_t *rgb_label = lv_label_create(screen);
    lv_label_set_text(rgb_label, "RGB *");
    lv_obj_set_pos(rgb_label, 4, 27);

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

    /* Eight sampled frames preserve the original idle motion with low flash use. */
    lv_timer_create(animate_gengar, 120, NULL);
    return screen;
}

#endif
