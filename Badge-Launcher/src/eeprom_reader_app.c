/* SPDX-License-Identifier: Apache-2.0 */

#include "eeprom_reader_app.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/drivers/eeprom.h>

LOG_MODULE_REGISTER(eeprom_reader_app, LOG_LEVEL_INF);

#define EEPROM_PAGE_BYTES 64U
#define EEPROM_ROW_BYTES 8U
#define EEPROM_LARGE_STEP 256U

static const struct device *const eeprom =
    DEVICE_DT_GET(DT_NODELABEL(board_eeprom));

static lv_obj_t *main_cont;
static lv_obj_t *offset_label;
static lv_obj_t *dump_label;
static lv_obj_t *status_label;
static size_t offset;
static int up_prev;
static int down_prev;
static int left_prev;
static int right_prev;
static int select_prev;

static size_t clamp_offset(size_t requested) {
  size_t size = eeprom_get_size(eeprom);
  size_t last_page = size > EEPROM_PAGE_BYTES ? size - EEPROM_PAGE_BYTES : 0U;

  return MIN(requested, last_page);
}

static void refresh_page(void) {
  uint8_t data[EEPROM_PAGE_BYTES];
  char text[512];
  size_t used = 0U;
  size_t size;
  int ret;

  if (!device_is_ready(eeprom)) {
    lv_label_set_text(dump_label, "EEPROM device is not ready");
    lv_label_set_text(status_label, "I2C0 / 0x50 unavailable");
    return;
  }

  size = eeprom_get_size(eeprom);
  offset = clamp_offset(offset);
  ret = eeprom_read(eeprom, offset, data, sizeof(data));
  if (ret < 0) {
    lv_label_set_text_fmt(dump_label, "Read failed: %d", ret);
    lv_label_set_text(status_label, "Select to retry");
    LOG_ERR("EEPROM read at 0x%04zx failed: %d", offset, ret);
    return;
  }

  for (size_t row = 0U; row < EEPROM_PAGE_BYTES / EEPROM_ROW_BYTES; row++) {
    size_t row_offset = row * EEPROM_ROW_BYTES;
    int written = snprintf(text + used, sizeof(text) - used, "%04zx: ",
                           offset + row_offset);

    if (written < 0 || (size_t)written >= sizeof(text) - used) {
      break;
    }
    used += (size_t)written;

    for (size_t col = 0U; col < EEPROM_ROW_BYTES; col++) {
      written = snprintf(text + used, sizeof(text) - used, "%02x ",
                         data[row_offset + col]);
      if (written < 0 || (size_t)written >= sizeof(text) - used) {
        break;
      }
      used += (size_t)written;
    }

    if (used + EEPROM_ROW_BYTES + 3U >= sizeof(text)) {
      break;
    }
    text[used++] = '|';
    for (size_t col = 0U; col < EEPROM_ROW_BYTES; col++) {
      uint8_t value = data[row_offset + col];

      text[used++] = (value >= 0x20U && value <= 0x7eU) ? (char)value : '.';
    }
    text[used++] = '|';
    text[used++] = '\n';
    text[used] = '\0';
  }

  lv_label_set_text(dump_label, text);
  lv_label_set_text_fmt(offset_label, "Offset 0x%04zx / %zu bytes", offset,
                        size);
  lv_label_set_text(status_label, "Read-only FT24C32A @ 0x50");
}

static void eeprom_reader_enter(void) {
  main_cont = lv_obj_create(lv_scr_act());
  lv_obj_set_size(main_cont, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(main_cont, lv_color_white(), 0);
  lv_obj_set_style_pad_all(main_cont, 5, 0);
  lv_obj_set_style_pad_gap(main_cont, 4, 0);
  lv_obj_set_flex_flow(main_cont, LV_FLEX_FLOW_COLUMN);
  lv_obj_clear_flag(main_cont, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *header = lv_obj_create(main_cont);
  lv_obj_set_size(header, LV_PCT(100), 36);
  lv_obj_set_style_pad_all(header, 4, 0);
  lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN,
                        LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *title = lv_label_create(header);
  lv_label_set_text(title, "EEPROM Reader");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);

  offset_label = lv_label_create(header);
  lv_obj_set_style_text_font(offset_label, &lv_font_montserrat_14, 0);

  dump_label = lv_label_create(main_cont);
  lv_obj_set_width(dump_label, LV_PCT(100));
  lv_obj_set_flex_grow(dump_label, 1);
  lv_obj_set_style_text_font(dump_label, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(dump_label, LV_TEXT_ALIGN_LEFT, 0);

  status_label = lv_label_create(main_cont);
  lv_obj_set_width(status_label, LV_PCT(100));
  lv_obj_set_style_text_align(status_label, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(status_label, &lv_font_montserrat_14, 0);

  lv_obj_t *hint = lv_label_create(main_cont);
  lv_label_set_text(hint,
                    "LEFT/RIGHT: 64  UP/DOWN: 256  SELECT: Refresh  BACK: Exit");
  lv_obj_set_width(hint, LV_PCT(100));
  lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, 0);

  offset = 0U;
  up_prev = gpio_pin_get_dt(&btn_up);
  down_prev = gpio_pin_get_dt(&btn_down);
  left_prev = gpio_pin_get_dt(&btn_left);
  right_prev = gpio_pin_get_dt(&btn_right);
  select_prev = gpio_pin_get_dt(&btn_select);
  refresh_page();
}

static void eeprom_reader_update(void) {
  int up = gpio_pin_get_dt(&btn_up);
  int down = gpio_pin_get_dt(&btn_down);
  int left = gpio_pin_get_dt(&btn_left);
  int right = gpio_pin_get_dt(&btn_right);
  int select = gpio_pin_get_dt(&btn_select);
  bool changed = false;

  if (left && !left_prev) {
    offset = offset >= EEPROM_PAGE_BYTES ? offset - EEPROM_PAGE_BYTES : 0U;
    changed = true;
  }
  if (right && !right_prev) {
    offset = clamp_offset(offset + EEPROM_PAGE_BYTES);
    changed = true;
  }
  if (up && !up_prev) {
    offset = offset >= EEPROM_LARGE_STEP ? offset - EEPROM_LARGE_STEP : 0U;
    changed = true;
  }
  if (down && !down_prev) {
    offset = clamp_offset(offset + EEPROM_LARGE_STEP);
    changed = true;
  }
  if (select && !select_prev) {
    changed = true;
  }

  up_prev = up;
  down_prev = down;
  left_prev = left;
  right_prev = right;
  select_prev = select;

  if (changed) {
    play_beep_move();
    refresh_page();
  }
}

static void eeprom_reader_exit(void) { main_cont = NULL; }

App eeprom_reader_app = {.name = "EEPROM Reader",
                         .enter = eeprom_reader_enter,
                         .update = eeprom_reader_update,
                         .exit = eeprom_reader_exit};
