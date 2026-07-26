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
- Pins Zephyr and DoomGeneric revisions in `west.yml` for reproducible builds.

Zephyr 4.4.1 is the latest stable release at the time of this update, but it was
cut before BeagleBadge support landed. The manifest therefore pins an exact
post-4.4 development revision (`4.4.99`) that contains the upstream board,
AM62L pinctrl/GPIO support, and the OMAP hardware I2C driver. Move the pin to a
stable tag once a Zephyr release containing the BeagleBadge board is available.

## Applications

The launcher contains badge mode, a DVD screensaver, a timer, chip tunes, a
serial monitor, a button test, an I2C scanner, and the following games:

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

The on-screen scanner probes normal 7-bit addresses (`0x08` through `0x77`) and
asks the Zephyr OMAP driver to recover the bus after a timeout or stuck-bus
condition. The same buses can be tested over the boot console:

```text
i2c scan i2c@20000000
i2c scan i2c@20010000
i2c scan i2c@20020000
```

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
west packages pip --install
west sdk install --toolchains aarch64-zephyr-elf

west build -p always \
  -b beaglebadge/am62l3/a53 \
  badge-launcher-zephyr/Badge-Launcher
```

The loadable image is `build/zephyr/zephyr.bin`.

For an existing workspace, run `west update` after any `west.yml` change and use
`west build -p always` after changing the devicetree overlay or Kconfig.

## Run from U-Boot with USB DFU

On the badge's U-Boot console:

```text
env set dfu_alt_info 'zephyr.bin ram 0x82000000 0x10000000'
dfu 0 ram 0
```

On the host:

```bash
sudo dfu-util -R -D build/zephyr/zephyr.bin
```

Then start the image from U-Boot:

```text
dcache flush
icache flush
dcache off
icache off
go 0x82000000
```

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
