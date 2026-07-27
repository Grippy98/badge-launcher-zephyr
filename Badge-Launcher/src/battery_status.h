/* SPDX-License-Identifier: Apache-2.0 */

#ifndef BADGE_BATTERY_STATUS_H
#define BADGE_BATTERY_STATUS_H

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/device.h>

enum badge_battery_state {
  BADGE_BATTERY_CHARGING,
  BADGE_BATTERY_DISCHARGING,
  BADGE_BATTERY_RELAXING,
};

struct badge_battery_summary {
  uint8_t state_of_charge_pct;
  int32_t current_ua;
  uint16_t flags;
  enum badge_battery_state state;
};

struct badge_battery_status {
  uint8_t state_of_charge_pct;
  uint8_t state_of_health_pct;
  int32_t voltage_uv;
  int32_t current_ua;
  int16_t temperature_decic;
  uint32_t remaining_capacity_uah;
  uint32_t full_charge_capacity_uah;
  uint32_t cycle_count;
  uint32_t runtime_to_empty_mins;
  uint32_t runtime_to_full_mins;
  uint16_t flags;
  bool present;
  enum badge_battery_state state;
};

const struct device *badge_battery_device(void);
int badge_battery_read_summary(struct badge_battery_summary *summary);
int badge_battery_read(struct badge_battery_status *status);

#endif /* BADGE_BATTERY_STATUS_H */
