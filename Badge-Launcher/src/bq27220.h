/* SPDX-License-Identifier: Apache-2.0 */

#ifndef BADGE_BQ27220_H
#define BADGE_BQ27220_H

#include <zephyr/sys/util.h>

/* BatteryStatus() low-byte bits used by the launcher. */
#define BQ27220_STATUS_DISCHARGING BIT(0)
#define BQ27220_STATUS_SYSTEM_DOWN BIT(1)
#define BQ27220_STATUS_BATTERY_PRESENT BIT(3)
#define BQ27220_STATUS_FULL_CHARGE BIT(9)

#endif /* BADGE_BQ27220_H */
