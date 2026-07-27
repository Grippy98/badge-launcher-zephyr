/* SPDX-License-Identifier: Apache-2.0 */

#include "battery_status.h"

#include <errno.h>
#include <zephyr/drivers/fuel_gauge.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>

#include "bq27220.h"

const struct device *badge_battery_device(void) {
  return DEVICE_DT_GET(DT_NODELABEL(fuel_gauge));
}

static enum badge_battery_state battery_state(uint16_t flags,
                                               int32_t current_ua) {
  if ((flags & BQ27220_STATUS_DISCHARGING) != 0U) {
    return BADGE_BATTERY_DISCHARGING;
  }
  if (current_ua > 0) {
    return BADGE_BATTERY_CHARGING;
  }
  return BADGE_BATTERY_RELAXING;
}

int badge_battery_read_summary(struct badge_battery_summary *summary) {
  static const fuel_gauge_prop_t props[] = {
      FUEL_GAUGE_RELATIVE_STATE_OF_CHARGE_PCT,
      FUEL_GAUGE_CURRENT_UA,
      FUEL_GAUGE_STATUS,
  };
  union fuel_gauge_prop_val values[ARRAY_SIZE(props)];
  const struct device *dev = badge_battery_device();
  int ret;

  if (summary == NULL) {
    return -EINVAL;
  }
  if (!device_is_ready(dev)) {
    return -ENODEV;
  }

  ret = fuel_gauge_get_props(dev, props, values, ARRAY_SIZE(props));
  if (ret < 0) {
    return ret;
  }

  summary->state_of_charge_pct = values[0].relative_state_of_charge_pct;
  summary->current_ua = values[1].current_ua;
  summary->flags = values[2].fg_status;
  summary->state = battery_state(summary->flags, summary->current_ua);

  return 0;
}

int badge_battery_read(struct badge_battery_status *status) {
  static const fuel_gauge_prop_t props[] = {
      FUEL_GAUGE_RELATIVE_STATE_OF_CHARGE_PCT,
      FUEL_GAUGE_STATE_OF_HEALTH,
      FUEL_GAUGE_VOLTAGE_UV,
      FUEL_GAUGE_CURRENT_UA,
      FUEL_GAUGE_TEMPERATURE_DK,
      FUEL_GAUGE_REMAINING_CAPACITY_UAH,
      FUEL_GAUGE_FULL_CHARGE_CAPACITY_UAH,
      FUEL_GAUGE_CYCLE_COUNT,
      FUEL_GAUGE_RUNTIME_TO_EMPTY_MINS,
      FUEL_GAUGE_RUNTIME_TO_FULL_MINS,
      FUEL_GAUGE_STATUS,
      FUEL_GAUGE_PRESENT_STATE,
  };
  union fuel_gauge_prop_val values[ARRAY_SIZE(props)];
  const struct device *dev = badge_battery_device();
  int ret;

  if (status == NULL) {
    return -EINVAL;
  }
  if (!device_is_ready(dev)) {
    return -ENODEV;
  }

  ret = fuel_gauge_get_props(dev, props, values, ARRAY_SIZE(props));
  if (ret < 0) {
    return ret;
  }

  status->state_of_charge_pct = values[0].relative_state_of_charge_pct;
  status->state_of_health_pct = values[1].state_of_health;
  status->voltage_uv = values[2].voltage_uv;
  status->current_ua = values[3].current_ua;
  status->temperature_decic = (int16_t)values[4].temperature_dk - 2731;
  status->remaining_capacity_uah = values[5].remaining_capacity_uah;
  status->full_charge_capacity_uah = values[6].full_charge_capacity_uah;
  status->cycle_count = values[7].cycle_count;
  status->runtime_to_empty_mins = values[8].runtime_to_empty_mins;
  status->runtime_to_full_mins = values[9].runtime_to_full_mins;
  status->flags = values[10].fg_status;
  status->present = values[11].present_state;

  status->state = battery_state(status->flags, status->current_ua);

  return 0;
}

static int cmd_battery(const struct shell *shell, size_t argc, char **argv) {
  struct badge_battery_status battery;
  const char *state;
  int temperature_abs;
  int ret;

  ARG_UNUSED(argc);
  ARG_UNUSED(argv);

  ret = badge_battery_read(&battery);
  if (ret < 0) {
    shell_error(shell, "BQ27220 read failed: %d", ret);
    return ret;
  }

  switch (battery.state) {
  case BADGE_BATTERY_CHARGING:
    state = "charging";
    break;
  case BADGE_BATTERY_DISCHARGING:
    state = "discharging";
    break;
  default:
    state = "relaxing";
    break;
  }

  temperature_abs = battery.temperature_decic < 0
                        ? -battery.temperature_decic
                        : battery.temperature_decic;

  shell_print(shell, "BQ27220 @ I2C0 0x55");
  shell_print(shell, "  battery: %s", battery.present ? "present" : "not detected");
  shell_print(shell, "  state: %s", state);
  shell_print(shell, "  charge: %u%%", battery.state_of_charge_pct);
  shell_print(shell, "  voltage: %ld mV", (long)(battery.voltage_uv / 1000));
  shell_print(shell, "  current: %ld mA", (long)(battery.current_ua / 1000));
  shell_print(shell, "  temperature: %s%d.%d C",
              battery.temperature_decic < 0 ? "-" : "", temperature_abs / 10,
              temperature_abs % 10);
  shell_print(shell, "  capacity: %lu / %lu mAh",
              (unsigned long)(battery.remaining_capacity_uah / 1000U),
              (unsigned long)(battery.full_charge_capacity_uah / 1000U));
  shell_print(shell, "  health: %u%%", battery.state_of_health_pct);
  shell_print(shell, "  cycles: %lu", (unsigned long)battery.cycle_count);
  shell_print(shell, "  time to empty/full: %lu / %lu min",
              (unsigned long)battery.runtime_to_empty_mins,
              (unsigned long)battery.runtime_to_full_mins);
  shell_print(shell, "  flags: 0x%04x", battery.flags);

  return 0;
}

SHELL_CMD_REGISTER(battery, NULL, "Read BQ27220 battery telemetry", cmd_battery);
