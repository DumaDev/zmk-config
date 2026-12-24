/*
 * Custom split OLED UI for the Corne (SSD1306, 128x32).
 * ZMK v0.3 / LVGL 8.
 *
 * Central half: active layer and keyboard status.
 * Peripheral half: animated monochrome Gengar sprite.
 */

#include <zephyr/kernel.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <lvgl.h>

#include <zmk/display/status_screen.h>
#include <zmk/keymap.h>

#if !defined(CONFIG_ZMK_SPLIT) || defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

static lv_obj_t *layer_label;
static lv_obj_t *hint_label;
static struct k_work_delayable refresh_work;

static void refresh_central(struct k_work *work) {
    if (layer_label == NULL) {
        return;
    }

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    const char *name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index));
    char text[24];

    if (name != NULL && name[0] != '\0') {
        snprintf(text, sizeof(text), "LAYER  %s", name);
    } else {
        snprintf(text, sizeof(text), "LAYER  %u", (unsigned int)index);
    }

    lv_label_set_text(layer_label, text);
    k_work_reschedule(&refresh_work, K_MSEC(350));
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "CORNE  //  ZMK");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 2, 1);

    layer_label = lv_label_create(screen);
    lv_label_set_text(layer_label, "LAYER  --");
    lv_obj_align(layer_label, LV_ALIGN_CENTER, 2, 0);

    hint_label = lv_label_create(screen);
    lv_label_set_text(hint_label, "QWERTY  |  RGB READY");
    lv_obj_align(hint_label, LV_ALIGN_BOTTOM_LEFT, 2, -1);

    k_work_init_delayable(&refresh_work, refresh_central);
    k_work_schedule(&refresh_work, K_MSEC(100));
    return screen;
}

#else /* peripheral half */

#define GENGAR_W 32
#define GENGAR_H 32
#define GENGAR_BYTES ((GENGAR_W * GENGAR_H + 7) / 8)

static uint8_t gengar_bitmap[2][GENGAR_BYTES];
static lv_img_dsc_t gengar_frames[2];
static lv_obj_t *gengar_image;
static uint8_t animation_frame;

static bool inside_polygon(int x, int y, const int16_t *points, size_t count) {
    bool inside = false;
    for (size_t i = 0, j = count - 1; i < count; j = i++) {
        int xi = points[i * 2], yi = points[i * 2 + 1];
        int xj = points[j * 2], yj = points[j * 2 + 1];
        bool crosses = ((yi > y) != (yj > y)) &&
                       (x < (xj - xi) * (y - yi) / (yj - yi) + xi);
        if (crosses) inside = !inside;
    }
    return inside;
}

static void set_pixel(uint8_t *bitmap, int x, int y, bool on) {
    if (x < 0 || x >= GENGAR_W || y < 0 || y >= GENGAR_H) return;
    size_t bit = (size_t)y * GENGAR_W + (size_t)x;
    uint8_t mask = (uint8_t)(0x80u >> (bit & 7u));
    if (on) bitmap[bit >> 3] |= mask;
    else bitmap[bit >> 3] &= (uint8_t)~mask;
}

static void fill_polygon(uint8_t *bitmap, const int16_t *points, size_t count) {
    for (int y = 0; y < GENGAR_H; y++) {
        for (int x = 0; x < GENGAR_W; x++) {
            if (inside_polygon(x, y, points, count)) set_pixel(bitmap, x, y, true);
        }
    }
}

static void build_gengar_frame(uint8_t *bitmap, bool alternate) {
    static const int16_t body[] = {
        5,14, 8,9, 7,4, 13,10, 17,7, 22,11, 28,6, 27,14,
        31,17, 28,23, 25,28, 19,31, 12,29, 7,26, 3,21, 0,17
    };
    static const int16_t left_spike[] = {3,17, 0,12, 5,14};
    static const int16_t right_spike[] = {27,17, 31,12, 28,20};
    fill_polygon(bitmap, body, sizeof(body) / sizeof(body[0]) / 2);
    fill_polygon(bitmap, left_spike, 3);
    fill_polygon(bitmap, right_spike, 3);

    /* Eyes and grin are transparent cut-outs in the silhouette. */
    for (int y = 14; y <= 18; y++) {
        for (int x = 9; x <= 13; x++) set_pixel(bitmap, x, y, false);
        for (int x = 19; x <= 23; x++) set_pixel(bitmap, x, y, false);
    }
    for (int x = 11; x <= 21; x++) {
        int y = alternate ? (x < 16 ? 23 : 22) : (x < 16 ? 22 : 23);
        set_pixel(bitmap, x, y, false);
    }
    set_pixel(bitmap, 15, 25, false);
    set_pixel(bitmap, 16, 25, false);
    if (alternate) {
        set_pixel(bitmap, 8, 11, true);
        set_pixel(bitmap, 24, 11, true);
    }
}

static void prepare_gengar_images(void) {
    for (int frame = 0; frame < 2; frame++) {
        memset(gengar_bitmap[frame], 0, GENGAR_BYTES);
        build_gengar_frame(gengar_bitmap[frame], frame != 0);
        gengar_frames[frame] = (lv_img_dsc_t) {
            .header.always_zero = 0,
            .header.w = GENGAR_W,
            .header.h = GENGAR_H,
            .header.cf = LV_IMG_CF_ALPHA_1BIT,
            .data_size = GENGAR_BYTES,
            .data = gengar_bitmap[frame],
        };
    }
}

static void animate_gengar(lv_timer_t *timer) {
    animation_frame ^= 1u;
    if (gengar_image != NULL) {
        lv_img_set_src(gengar_image, &gengar_frames[animation_frame]);
    }
}

lv_obj_t *zmk_display_status_screen(void) {
    prepare_gengar_images();

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "GENGAR");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 2, 1);

    lv_obj_t *subtitle = lv_label_create(screen);
    lv_label_set_text(subtitle, "CORNE  //  ONLINE");
    lv_obj_align(subtitle, LV_ALIGN_BOTTOM_LEFT, 2, -1);

    gengar_image = lv_img_create(screen);
    lv_img_set_src(gengar_image, &gengar_frames[0]);
    lv_obj_set_style_img_recolor(gengar_image, lv_color_white(), 0);
    lv_obj_set_style_img_recolor_opa(gengar_image, LV_OPA_COVER, 0);
    lv_obj_align(gengar_image, LV_ALIGN_RIGHT_MID, -5, 0);

    lv_timer_create(animate_gengar, 450, NULL);
    return screen;
}

#endif
