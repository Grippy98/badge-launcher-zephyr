# BeagleBadge Launcher for Zephyr

An LVGL launcher, collection of games, and hardware tools for the AM62L3-based
[BeagleBadge](https://www.beagleboard.org/boards/beaglebadge). The application
runs on the Cortex-A53 cores under Zephyr and drives the badge's 400x300 e-paper
display.

## Status

- Builds for the upstream `beaglebadge/am62l3/a53` board target.
- Uses the AM62L hardware I2C controllers instead of GPIO bit-banged buses.
- Uses the upstream button definitions; the old out-of-tree button patch is no
  longer required.
- Configures the schematic-correct RGB LED and passive buzzer GPIOs.
- Carries focused Zephyr patches for the SSD1683 panel layout and OMAP I2C
  polling driver until those fixes are available upstream.
- Pins Zephyr and DoomGeneric revisions in `west.yml` for reproducible builds.

Zephyr 4.4.1 is the latest stable release at the time of this update, but it was
cut before BeagleBadge support landed. The manifest therefore pins an exact
post-4.4 development revision (`4.4.99`) that contains the upstream board,
AM62L pinctrl/GPIO support, and the OMAP hardware I2C driver. Move the pin to a
stable tag once a Zephyr release containing the BeagleBadge board is available.

## Applications

The launcher contains badge mode, a DVD screensaver, a timer, chip tunes, a
serial monitor, a button test, an I2C scanner, a read-only board EEPROM viewer,
and a BQ27220 fuel-gauge dashboard. The menu status bar also shows the live
battery level and charge/discharge state, matching the original Linux launcher.
The included games are:

- Beaglegotchi
- Snake
- Beagle Run
- Space Invaders
- Brick Breaker
- Beagle Man
- Froggr
- Doom

## Hardware I2C

The three UI choices map directly to AM62L hardware controllers at 100 kHz:

| UI bus | Zephyr device | Badge connections |
| --- | --- | --- |
| I2C 0 | `main_i2c0` (`i2c@20000000`) | Board EEPROM, LSM6DS3TR-C IMU, BQ27220 fuel gauge, optional SHT40 |
| I2C 1 | `main_i2c1` (`i2c@20010000`) | Qwiic, mikroBUS, DSI, and Grove connectors |
| I2C 2 | `main_i2c2` (`i2c@20020000`) | Second Qwiic connector |

The on-screen scanner probes normal 7-bit addresses (`0x08` through `0x77`) with
a one-byte read. The OMAP controller does not have a reliable zero-length
address-only transfer, so Zephyr's generic `i2c scan` shell command intentionally
reports no devices with this driver patch. A read probe can miss a write-only
target, but avoids modifying a target register.

The scanner attempts recovery and stops after a timeout or stuck-bus condition.
An empty Qwiic bus may report this condition because its device-provided pull-ups
are absent. Known onboard devices can be tested over the boot console:

```text
i2c direct_read i2c@20000000 0x50 1
i2c direct_read i2c@20000000 0x55 1
i2c read_byte i2c@20000000 0x6a 0x0f
```

On the tested Rev A badge, these commands read the EEPROM and fuel gauge and
return the IMU's expected `WHO_AM_I` value of `0x6a`. The optional SHT40 at
`0x44` did not acknowledge under either Linux or Zephyr.

The FT24C32A board-ID EEPROM is registered through Zephyr's EEPROM API as a
4096-byte, 16-bit-addressed, read-only device. The `EEPROM Reader` tool pages
through its contents without offering a write action. The EEPROM shell is also
enabled for diagnostics; devicetree's `read-only` property makes shell write and
fill operations fail with `-EACCES`.

The BQ27220 is exposed through Zephyr's generic fuel-gauge API by a local,
read-only driver. It reports state of charge and health, voltage, current,
temperature, remaining/full capacity, cycle count, runtime estimates, presence,
and status flags. It deliberately does not implement unsealing, calibration,
configuration, or set-property operations. The serial shell's `battery` command
prints the same typed telemetry used by the dashboard.

These mappings are based on the
[BeagleBadge Rev A V0.7 schematic](https://github.com/beagleboard/BeagleBadge/blob/main/design/BeagleBadge_RevA_V0.7_SCH_251107.pdf).
Physical validation on each badge revision is still required before treating a
successful build as a hardware acceptance test.

## Build

The repository is a west manifest project. Start with an empty workspace so
Zephyr, LVGL, and DoomGeneric are checked out at their pinned revisions:

```bash
mkdir beaglebadge-workspace
cd beaglebadge-workspace

python3 -m venv .venv
source .venv/bin/activate
python -m pip install west

west init -m https://github.com/Grippy98/badge-launcher-zephyr --mr main
west update

for patch in badge-launcher-zephyr/patches/zephyr/*.patch; do
  git -C deps/zephyr apply "$PWD/$patch"
done

west packages pip --install
west sdk install --toolchains aarch64-zephyr-elf

west build -p always \
  -b beaglebadge/am62l3/a53 \
  badge-launcher-zephyr/Badge-Launcher
```

The loadable image is `build/zephyr/zephyr.bin`.

Apply the dependency patches once after a clean `west update`. For an existing
workspace, run `west update` after any `west.yml` change, reapply the patches if
Zephyr was reset to its pinned revision, and use `west build -p always` after
changing the devicetree overlay or Kconfig.

## Install from U-Boot with USB DFU

The current BeagleBadge U-Boot boot selector looks for `zephyr.bin` in the root
of the SD card's FAT boot partition. To update that file directly, run this on
the badge's U-Boot console:

```text
env set dfu_alt_info 'zephyr.bin fat 1 1'
dfu 0 mmc 1
```

Then run this on the host:

```bash
dfu-util -a zephyr.bin -D build/zephyr/zephyr.bin
```

Exit DFU with Ctrl-C on the U-Boot console, reset, and choose
`Zephyr / Badge Launcher`. This is the preferred development path because the
boot selector performs the complete AM62L handoff before starting Zephyr.

For a temporary RAM-only download, use:

On the badge's U-Boot console:

```text
env set dfu_alt_info 'zephyr.bin ram 0x82000000 0x10000000'
dfu 0 ram 0
```

On the host:

```bash
dfu-util -a zephyr.bin -D build/zephyr/zephyr.bin
```

Then start the image from U-Boot:

```text
dcache flush
icache flush
dcache off
icache off
go 0x82000000
```

## Rebooting from Zephyr

Software reset is available from the serial shell through the AM62L PSCI
firmware interface:

```text
kernel reboot cold
kernel reboot warm
```

Cold reset uses PSCI `SYSTEM_RESET`. Warm reset uses `SYSTEM_RESET2` when the
installed TF-A supports it; otherwise the included Zephyr patch safely falls
back to a cold reset. Both paths return to the normal U-Boot boot selector.

## SD-card development boot

With a FAT16/FAT32 SD-card boot partition, copy `zephyr.bin` to the partition
and add a `uEnv.txt` containing:

```text
uenvcmd=fatload mmc 1:1 0x82000000 zephyr.bin; dcache flush; icache flush; dcache off; icache off; go 0x82000000
```

The legacy OSPI boot partition can still be installed from U-Boot if needed:

```text
sf probe
fatload mmc 1:1 ${loadaddr} tiboot3.bin
sf update ${loadaddr} 0x0 ${filesize}
fatload mmc 1:1 ${loadaddr} tispl.bin
sf update ${loadaddr} 0x80000 ${filesize}
fatload mmc 1:1 ${loadaddr} u-boot.img
sf update ${loadaddr} 0x280000 ${filesize}
```

## Dependency updates

Update revisions intentionally rather than tracking floating branches:

1. Change the Zephyr or DoomGeneric SHA in `west.yml`.
2. Run `west update`.
3. Perform a pristine launcher build.
4. Test the display, all six buttons, RGB LED, buzzer, and all three I2C buses
   on hardware.

Zephyr's upstream board documentation is available at
[docs.zephyrproject.org](https://docs.zephyrproject.org/latest/boards/beagle/beaglebadge/doc/index.html).
