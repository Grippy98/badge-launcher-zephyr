/* SPDX-License-Identifier: Apache-2.0 */

#include "fuel_gauge_app.h"

#include <stdio.h>
#include <string.h>

#include "battery_status.h"

LOG_MODULE_REGISTER(fuel_gauge_app, LOG_LEVEL_INF);

#define FUEL_GAUGE_REFRESH_MS 5000

static lv_obj_t *main_cont;
static lv_obj_t *battery_icon_label;
static lv_obj_t *soc_label;
static lv_obj_t *state_label;
static lv_obj_t *details_label;
static lv_obj_t *status_label;
static int64_t last_refresh;
static char last_icon[8];
static char last_soc[12];
static char last_state[24];
static char last_details[256];
static char last_status[64];

static const char *battery_icon(uint8_t percent) {
  if (percent > 90U) {
    return LV_SYMBOL_BATTERY_FULL;
  }
  if (percent > 70U) {
    return LV_SYMBOL_BATTERY_3;
  }
  if (percent > 50U) {
    return LV_SYMBOL_BATTERY_2;
  }
  if (percent > 20U) {
    return LV_SYMBOL_BATTERY_1;
  }
  return LV_SYMBOL_BATTERY_EMPTY;
}

static void set_label_if_changed(lv_obj_t *label, char *previous,
                                 size_t previous_size, const char *text) {
  if (strcmp(previous, text) == 0) {
    return;
  }

  snprintf(previous, previous_size, "%s", text);
  lv_label_set_text(label, previous);
}

static void refresh_fuel_gauge(bool force) {
  struct badge_battery_status battery;
  char icon[8];
  char soc[12];
  char state[24];
  char details[256];
  char status[64];
  const char *state_text;
  uint32_t estimate;
  const char *estimate_kind;
  int temperature_abs;
  const char *temperature_sign;
  int64_t now = k_uptime_get();
  int ret;

  if (!force && now - last_refresh < FUEL_GAUGE_REFRESH_MS) {
    return;
  }
  last_refresh = now;

  ret = badge_battery_read(&battery);
  if (ret < 0) {
    snprintf(status, sizeof(status), "Read failed: %d (SELECT to retry)", ret);
    set_label_if_changed(status_label, last_status, sizeof(last_status), status);
    LOG_ERR("Fuel-gauge refresh failed: %d", ret);
    return;
  }

  switch (battery.state) {
  case BADGE_BATTERY_CHARGING:
    state_text = "Charging " LV_SYMBOL_CHARGE;
    estimate = battery.runtime_to_full_mins;
    estimate_kind = "full";
    break;
  case BADGE_BATTERY_DISCHARGING:
    state_text = "Discharging v";
    estimate = battery.runtime_to_empty_mins;
    estimate_kind = "empty";
    break;
  default:
    state_text = "Relaxing =";
    estimate = UINT16_MAX;
    estimate_kind = "";
    break;
  }

  temperature_sign = battery.temperature_decic < 0 ? "-" : "";
  temperature_abs = battery.temperature_decic < 0
                        ? -battery.temperature_decic
                        : battery.temperature_decic;

  snprintf(icon, sizeof(icon), "%s", battery_icon(battery.state_of_charge_pct));
  snprintf(soc, sizeof(soc), "%u%%", battery.state_of_charge_pct);
  snprintf(state, sizeof(state), "%s", state_text);
  snprintf(details, sizeof(details),
           "Voltage: %ld.%03ld V     Current: %ld mA\n"
           "Temperature: %s%d.%d C\n"
           "Capacity: %lu / %lu mAh\n"
           "Health: %u%%     Cycles: %lu\n"
           "Battery: %s%s%s%s",
           (long)(battery.voltage_uv / 1000000),
           (long)((battery.voltage_uv / 1000) % 1000),
           (long)(battery.current_ua / 1000), temperature_sign,
           temperature_abs / 10, temperature_abs % 10,
           (unsigned long)(battery.remaining_capacity_uah / 1000U),
           (unsigned long)(battery.full_charge_capacity_uah / 1000U),
           battery.state_of_health_pct, (unsigned long)battery.cycle_count,
           battery.present ? "Present" : "Not detected",
           estimate != UINT16_MAX ? "     Time to " : "",
           estimate != UINT16_MAX ? estimate_kind : "",
           estimate != UINT16_MAX ? " shown below" : "");

  if (estimate != UINT16_MAX) {
    snprintf(status, sizeof(status), "Time to %s: %lu h %02lu min",
             estimate_kind, (unsigned long)(estimate / 60U),
             (unsigned long)(estimate % 60U));
  } else {
    snprintf(status, sizeof(status), "Auto-refresh every 5 seconds");
  }

  set_label_if_changed(battery_icon_label, last_icon, sizeof(last_icon), icon);
  set_label_if_changed(soc_label, last_soc, sizeof(last_soc), soc);
  set_label_if_changed(state_label, last_state, sizeof(last_state), state);
  set_label_if_changed(details_label, last_details, sizeof(last_details),
                       details);
  set_label_if_changed(status_label, last_status, sizeof(last_status), status);
}

static void fuel_gauge_enter(void) {
  memset(last_icon, 0, sizeof(last_icon));
  memset(last_soc, 0, sizeof(last_soc));
  memset(last_state, 0, sizeof(last_state));
  memset(last_details, 0, sizeof(last_details));
  memset(last_status, 0, sizeof(last_status));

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
  lv_label_set_text(title, "Fuel Gauge");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);

  lv_obj_t *device_label = lv_label_create(header);
  lv_label_set_text(device_label, "BQ27220 @ I2C0:0x55");
  lv_obj_set_style_text_font(device_label, &lv_font_montserrat_14, 0);

  lv_obj_t *summary = lv_obj_create(main_cont);
  lv_obj_set_size(summary, LV_PCT(100), 72);
  lv_obj_set_style_border_width(summary, 0, 0);
  lv_obj_set_style_bg_opa(summary, LV_OPA_TRANSP, 0);
  lv_obj_set_style_pad_all(summary, 0, 0);
  lv_obj_set_style_pad_gap(summary, 10, 0);
  lv_obj_set_flex_flow(summary, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(summary, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);

  battery_icon_label = lv_label_create(summary);
  lv_obj_set_style_text_font(battery_icon_label, &lv_font_montserrat_24, 0);

  soc_label = lv_label_create(summary);
  lv_obj_set_style_text_font(soc_label, &lv_font_montserrat_48, 0);

  state_label = lv_label_create(summary);
  lv_obj_set_style_text_font(state_label, &lv_font_montserrat_18, 0);

  details_label = lv_label_create(main_cont);
  lv_obj_set_width(details_label, LV_PCT(100));
  lv_obj_set_flex_grow(details_label, 1);
  lv_obj_set_style_text_font(details_label, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(details_label, LV_TEXT_ALIGN_CENTER, 0);

  status_label = lv_label_create(main_cont);
  lv_obj_set_width(status_label, LV_PCT(100));
  lv_obj_set_style_text_align(status_label, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(status_label, &lv_font_montserrat_14, 0);

  lv_obj_t *hint = lv_label_create(main_cont);
  lv_label_set_text(hint, "SELECT: Refresh now     BACK: Exit");
  lv_obj_set_width(hint, LV_PCT(100));
  lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, 0);

  last_refresh = 0;
  refresh_fuel_gauge(true);
}

static void fuel_gauge_update(void) {
  static int select_prev;
  int select = gpio_pin_get_dt(&btn_select);

  refresh_fuel_gauge(select && !select_prev);
  select_prev = select;
}

static void fuel_gauge_exit(void) { main_cont = NULL; }

App fuel_gauge_app = {.name = "Fuel Gauge",
                      .enter = fuel_gauge_enter,
                      .update = fuel_gauge_update,
                      .exit = fuel_gauge_exit};
