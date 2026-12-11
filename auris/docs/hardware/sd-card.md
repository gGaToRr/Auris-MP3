# microSD card wiring

The player reads its `.mp3` files from a real microSD card and the log daemon
writes to the same card. The card is mounted at `/sdcard`, replacing the FAT
image that used to be built into SPI flash.

## Hardware

- Board: ESP32-S3 DevKitC-1
- Module: generic SPI microSD adapter (3.3 V, 6 pins)
- Interface: SPI mode, dedicated **SPI3** bus

The LCD already owns SPI2 (SCLK GPIO12, MOSI GPIO11, CS GPIO10), so the card is
kept on its own bus. Card traffic therefore never competes with display
transfers.

## Wiring

| microSD module | ESP32-S3 DevKitC-1 | Notes |
| --- | --- | --- |
| VCC | 3V3 or 5V | See the power note below |
| GND | GND | Common ground |
| CS | GPIO4 | Chip select |
| SCK | GPIO40 | SPI clock |
| MOSI | GPIO38 | Module DI / CMD |
| MISO | GPIO39 | Module DO / DAT0 |

Card detect (CD) and write protect (WP) are not used; the firmware does not
poll for card insertion.

### Power note
Most cheap adapters carry an AMS1117-style 3.3 V regulator and a level shifter.
Those need **5 V on VCC** (the DevKit's `5V`/`VBUS` pin): feeding 3.3 V into
the regulator leaves too little headroom and the card browns out. If your
module has no regulator (3.3 V-only board), use `3V3` instead. In both cases the
signal lines are 3.3 V and connect directly.

If the adapter has no pull-ups, add 10 kΩ from CS, MOSI and MISO to 3.3 V.
Long jumper wires at 20 MHz are also a common source of mount failures; keep
them short.

### Pin choices

| Pin | Why |
| --- | --- |
| GPIO4 | Free, not a strapping pin, no onboard function |
| GPIO38/39/40 | Free on the DevKitC-1; outside the octal PSRAM/flash range (GPIO33-37) |
| SPI3 | Keeps the card off the LCD's SPI2 bus |

Avoid GPIO0, GPIO3, GPIO45 and GPIO46 (strapping), GPIO19/20 (USB
Serial/JTAG), GPIO33-37 (octal PSRAM/flash) and GPIO48 (onboard RGB LED).

GPIO39 and GPIO40 are also the ESP32-S3's external JTAG pins (MTCK/MTDO). That
does not affect the default USB Serial/JTAG console, but an external JTAG probe
cannot be used while the card is wired to these pins.

## Card preparation

- The card must contain a **FAT32** filesystem. ESP-IDF's FatFS has exFAT
  disabled (`FF_FS_EXFAT == 0`), so a factory-formatted 64 GB+ SDXC card will
  fail to mount until it is reformatted as FAT32 (use Rufus or a similar tool).
- Put tracks in the root: `/sdcard/*.mp3`. Subdirectories are not scanned.
- Logs are written to `/sdcard/logs/`.
- The firmware never formats the card automatically, and mounting is
  non-fatal: if no card is present the display still boots and playback simply
  has no tracks.

## Firmware behaviour

- `sd_storage_mount()` runs at boot before the log daemon.
- On failure the error is logged and the rest of the application continues.
- Serial console commands:
  - `sd` — show mount state, card info and track count
  - `rescan` — mount the card if needed and rescan `/sdcard` for `.mp3` files
- `sd_storage_unmount()` releases the card and the SPI3 bus.

## Files

- `main/storage/sd_storage.c` — SPI bus setup and FATFS mount
- `main/storage/sd_storage.h` — public API
- `main/auris.c` — mount call, `sd` and `rescan` commands
