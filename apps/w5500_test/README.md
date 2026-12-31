# w5500_test

BCM-only Unity hardware test app for the WIZnet W5500 Lite Ethernet module
driver (`drivers/w5500/`). Built from `test_apps/apps.json` for `bcm2xxx`
(Raspberry Pi 3B+). Tests use the real chip via `w5500_bus_from_spi()`.

The app checks `VERSIONR` (`0x04`) and W5500 initialization (including the
MACRAW socket). The PHY link check is ignored when the cable is unplugged.

The first hardware test is a `VERSIONR` read (expect `0x04`), which proves
power, SPI wiring, and the bit-banged transaction before any MACRAW work.

## Wiring

Pin table: `platform/bcm2xxx/bcm_2xxx_spi.c`. Bring-up log: `../../W5500_BRINGUP_NOTES.md`.

| W5500 Lite | Pi header pin | GPIO | Config pin id |
|------------|---------------|------|---------------|
| V          | 17 (or 1)     | 3V3  | -             |
| G          | 39            | GND  | -             |
| SCK        | 40            | 21   | `SPI_MODULE_PIN_ID__SCLK` |
| MO         | 38            | 20   | `SPI_MODULE_PIN_ID__MOSI` |
| MI         | 35            | 19   | `SPI_MODULE_PIN_ID__MISO` |
| CS         | 36            | 16   | `SPI_MODULE_PIN_ID__CS_0` |
| RST        | 37            | 26   | `NET_HW_MODULE_PIN_ID__RST` |
| INT        | 33            | 13   | `NET_HW_MODULE_PIN_ID__INT` (optional) |

The W5500 Lite is 3.3 V only. `NC` and the second `G` stay unconnected.

- [docs/wiring_bench.png](./docs/wiring_bench.png): drawn in the bench
  orientation (USB ports up, header on the left, pin 1 at the bottom of the
  inner column).
- [docs/wiring_pinout.png](./docs/wiring_pinout.png): same wiring in the
  standard pinout.xyz orientation (pin 1 top-left).
- [docs/draw_wiring_bench.py](./docs/draw_wiring_bench.py): regenerates the
  bench diagram (`pip install pillow`, then run it).

![Bench wiring](./docs/wiring_bench.png)
