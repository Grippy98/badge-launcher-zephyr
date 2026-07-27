/*
 * Read-only Zephyr fuel-gauge driver for the Texas Instruments BQ27220.
 *
 * Standard data commands remain readable while the gauge is sealed. This
 * driver intentionally implements no set-property, unseal, configuration, or
 * control-command path so the launcher's diagnostics cannot alter calibration.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT ti_bq27220

#include <zephyr/device.h>
#include <zephyr/drivers/fuel_gauge.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>

#include "bq27220.h"

LOG_MODULE_REGISTER(bq27220, CONFIG_FUEL_GAUGE_LOG_LEVEL);

enum bq27220_register {
  BQ27220_REG_TEMPERATURE = 0x06,
  BQ27220_REG_VOLTAGE = 0x08,
  BQ27220_REG_BATTERY_STATUS = 0x0a,
  BQ27220_REG_CURRENT = 0x0c,
  BQ27220_REG_REMAINING_CAPACITY = 0x10,
  BQ27220_REG_FULL_CHARGE_CAPACITY = 0x12,
  BQ27220_REG_AVERAGE_CURRENT = 0x14,
  BQ27220_REG_TIME_TO_EMPTY = 0x16,
  BQ27220_REG_TIME_TO_FULL = 0x18,
  BQ27220_REG_CYCLE_COUNT = 0x2a,
  BQ27220_REG_STATE_OF_CHARGE = 0x2c,
  BQ27220_REG_STATE_OF_HEALTH = 0x2e,
  BQ27220_REG_CHARGING_VOLTAGE = 0x30,
  BQ27220_REG_CHARGING_CURRENT = 0x32,
  BQ27220_REG_DESIGN_CAPACITY = 0x3c,
};

struct bq27220_config {
  struct i2c_dt_spec i2c;
};

static int bq27220_read_word(const struct device *dev, uint8_t reg,
                             uint16_t *value) {
  const struct bq27220_config *config = dev->config;
  uint8_t data[2];
  int ret;

  ret = i2c_write_read_dt(&config->i2c, &reg, sizeof(reg), data, sizeof(data));
  if (ret < 0) {
    LOG_ERR("register 0x%02x read failed: %d", reg, ret);
    return ret;
  }

  *value = sys_get_le16(data);
  return 0;
}

static int bq27220_get_property(const struct device *dev,
                                fuel_gauge_prop_t prop,
                                union fuel_gauge_prop_val *value) {
  uint16_t raw = 0U;
  int ret;

  switch (prop) {
  case FUEL_GAUGE_AVG_CURRENT_UA:
    ret = bq27220_read_word(dev, BQ27220_REG_AVERAGE_CURRENT, &raw);
    value->avg_current_ua = (int16_t)raw * 1000;
    break;
  case FUEL_GAUGE_CURRENT_UA:
    ret = bq27220_read_word(dev, BQ27220_REG_CURRENT, &raw);
    value->current_ua = (int16_t)raw * 1000;
    break;
  case FUEL_GAUGE_CYCLE_COUNT:
    ret = bq27220_read_word(dev, BQ27220_REG_CYCLE_COUNT, &raw);
    value->cycle_count = raw;
    break;
  case FUEL_GAUGE_FLAGS:
    ret = bq27220_read_word(dev, BQ27220_REG_BATTERY_STATUS, &raw);
    value->flags = raw;
    break;
  case FUEL_GAUGE_FULL_CHARGE_CAPACITY_UAH:
    ret = bq27220_read_word(dev, BQ27220_REG_FULL_CHARGE_CAPACITY, &raw);
    value->full_charge_capacity_uah = (uint32_t)raw * 1000U;
    break;
  case FUEL_GAUGE_PRESENT_STATE:
    ret = bq27220_read_word(dev, BQ27220_REG_BATTERY_STATUS, &raw);
    value->present_state = (raw & BQ27220_STATUS_BATTERY_PRESENT) != 0U;
    break;
  case FUEL_GAUGE_REMAINING_CAPACITY_UAH:
    ret = bq27220_read_word(dev, BQ27220_REG_REMAINING_CAPACITY, &raw);
    value->remaining_capacity_uah = (uint32_t)raw * 1000U;
    break;
  case FUEL_GAUGE_RUNTIME_TO_EMPTY_MINS:
    ret = bq27220_read_word(dev, BQ27220_REG_TIME_TO_EMPTY, &raw);
    value->runtime_to_empty_mins = raw;
    break;
  case FUEL_GAUGE_RUNTIME_TO_FULL_MINS:
    ret = bq27220_read_word(dev, BQ27220_REG_TIME_TO_FULL, &raw);
    value->runtime_to_full_mins = raw;
    break;
  case FUEL_GAUGE_RELATIVE_STATE_OF_CHARGE_PCT:
    ret = bq27220_read_word(dev, BQ27220_REG_STATE_OF_CHARGE, &raw);
    value->relative_state_of_charge_pct = (uint8_t)MIN(raw, 100U);
    break;
  case FUEL_GAUGE_TEMPERATURE_DK:
    ret = bq27220_read_word(dev, BQ27220_REG_TEMPERATURE, &raw);
    value->temperature_dk = raw;
    break;
  case FUEL_GAUGE_VOLTAGE_UV:
    ret = bq27220_read_word(dev, BQ27220_REG_VOLTAGE, &raw);
    value->voltage_uv = (int32_t)raw * 1000;
    break;
  case FUEL_GAUGE_CHARGE_CURRENT_UA:
    ret = bq27220_read_word(dev, BQ27220_REG_CHARGING_CURRENT, &raw);
    value->chg_current_ua = (uint32_t)raw * 1000U;
    break;
  case FUEL_GAUGE_CHARGE_VOLTAGE_UV:
    ret = bq27220_read_word(dev, BQ27220_REG_CHARGING_VOLTAGE, &raw);
    value->chg_voltage_uv = (uint32_t)raw * 1000U;
    break;
  case FUEL_GAUGE_STATUS:
    ret = bq27220_read_word(dev, BQ27220_REG_BATTERY_STATUS, &raw);
    value->fg_status = raw;
    break;
  case FUEL_GAUGE_DESIGN_CAPACITY:
    ret = bq27220_read_word(dev, BQ27220_REG_DESIGN_CAPACITY, &raw);
    value->design_cap = raw;
    break;
  case FUEL_GAUGE_STATE_OF_HEALTH:
    ret = bq27220_read_word(dev, BQ27220_REG_STATE_OF_HEALTH, &raw);
    value->state_of_health = (uint8_t)MIN(raw, 100U);
    break;
  default:
    return -ENOTSUP;
  }

  return ret;
}

static int bq27220_init(const struct device *dev) {
  const struct bq27220_config *config = dev->config;
  uint16_t voltage_mv;
  int ret;

  if (!i2c_is_ready_dt(&config->i2c)) {
    LOG_ERR("I2C bus is not ready");
    return -ENODEV;
  }

  ret = bq27220_read_word(dev, BQ27220_REG_VOLTAGE, &voltage_mv);
  if (ret < 0) {
    return ret;
  }
  if (voltage_mv > 6000U) {
    LOG_ERR("invalid cell voltage: %u mV", voltage_mv);
    return -EIO;
  }

  LOG_INF("BQ27220 ready at 0x%02x (%u mV)", config->i2c.addr, voltage_mv);
  return 0;
}

static DEVICE_API(fuel_gauge, bq27220_api) = {
    .get_property = bq27220_get_property,
};

#define BQ27220_DEFINE(inst)                                                  \
  static const struct bq27220_config bq27220_config_##inst = {               \
      .i2c = I2C_DT_SPEC_INST_GET(inst),                                     \
  };                                                                          \
  DEVICE_DT_INST_DEFINE(inst, bq27220_init, NULL, NULL,                       \
                        &bq27220_config_##inst, POST_KERNEL,                  \
                        CONFIG_FUEL_GAUGE_INIT_PRIORITY, &bq27220_api);

DT_INST_FOREACH_STATUS_OKAY(BQ27220_DEFINE)
