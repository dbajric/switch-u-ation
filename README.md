# Switch-U-Ation

Custom ESPHome firmware for several off-the-shelf smart switches, dimmers, and
receptacles. It runs on an ESP32 that **replaces the device's original wireless
module** — see [Hardware modification required](#hardware-modification-required).

## ⚠️ Safety Warning

**These devices are wired directly to mains (line) voltage. Working on them can
expose you to lethal electric shock and creates a risk of fire.**

- Always disconnect power at the breaker before opening, wiring, or handling any
  device. Verify the circuit is de-energized before touching it.
- Mains-voltage wiring should be performed by a qualified, licensed electrician
  in accordance with your local electrical codes.
- Replacing the wireless module and running custom firmware almost certainly
  **voids the manufacturer's warranty** and any safety certification
  (UL/CSA/ETL, etc.) the device carried. It may also affect its radio approval —
  see [Radio certification](#radio-certification).
- This firmware is provided **"as is", with no warranty of any kind**. You
  assume all risk. Neither the author nor any contributor is liable for any
  injury, death, property damage, or loss resulting from its use. See the
  [LICENSE](LICENSE) for the full disclaimer of warranty and limitation of
  liability.

If you are not comfortable working safely with mains voltage, **do not proceed.**

## Disclaimer

This is an **independent, unofficial** project. It is **not affiliated with,
endorsed by, sponsored by, or supported by Schneider Electric or Legrand** (or
any of their subsidiaries or affiliates).

All product names, model numbers, trademarks, and brands are the property of
their respective owners and are used here for identification and compatibility
purposes only.

The behavior of these devices was determined through **independent reverse
engineering, carried out solely for the purpose of interoperability** — to let
hardware you already own work with open software such as ESPHome and Home
Assistant. The protocols, command sequences, and checksum/calibration values
were observed empirically and may be incomplete or inaccurate. They are not
based on any official documentation and may change or break with future hardware
or firmware revisions.

This repository contains **no manufacturer firmware, firmware dumps, datasheets,
service manuals, internal protocol specifications, or decompiled code**. Every
protocol detail here is the author's own description of bytes observed on the
wire while operating hardware they own (black-box observation). Contributions are
held to the same standard — see [CONTRIBUTING](CONTRIBUTING.md).

## Hardware modification required

The wireless modules in these devices are locked and cannot be reflashed. This
project does not bypass or modify the original module's protections; the module
is removed and replaced. To use this firmware, you have to open the device and
replace its module with an ESP32:

| Devices | Replacement |
|---------|-------------|
| Square D | ESP32-WROOM-32E module |
| Legrand | ESP32-C3-MINI-1-**H4** module (high-temperature variant — see below) |

**Legrand: use the `-H4` variant if you can.** The ESP32-C3-MINI-1 is sold in
several variants, and the suffix after `MINI-1` matters. `-H4` is the
high-temperature version, rated for 105 °C ambient; the standard `-N4` is
rated for 85 °C. Every ESP32-C3-MINI-1 variant runs this firmware, but the
module sits inside a closed wall box next to mains electronics that get warm
(dimmers especially). The `-H4` has the most headroom for that, so it is the
recommended choice. Check the full part number when you buy: a listing that
just says "ESP32-C3-MINI-1" may not be the `-H4`.

Keep the original module in case you want to restore the device.

### Radio certification

These devices were sold with a radio approval (FCC in the US, ISED in Canada)
that covers them with their original wireless module. Replacing the module is a
modification the manufacturer has not approved. FCC rules (47 CFR § 15.21)
require manuals to warn that such changes could void the user's authority to
operate the equipment. Any FCC or IC number printed on the device refers to the
original hardware, not to the modified device.

If you go ahead, use a replacement module that has its own FCC/ISED
certification, and follow the module manufacturer's installation instructions,
including those for the antenna. A certified module does **not** make the
modified device certified. Rules differ between countries, and you are
responsible for complying with those that apply to you.

TODO: for each device, list the exact ESP32 module used, its FCC ID and IC
number, and its antenna type.

## Supported Schneider Electric Square D Models
* Switch: SQR141U1WHWM — [example config](esphome/example-squared-switch.yaml)
* Dimmer: SQR226U1WHW — [example config](esphome/example-squared-dimmer.yaml)
* Receptacle: SQR441U1WHW — [example config](esphome/example-squared-receptacle.yaml)

## Supported Legrand Models
* Switch: WWMRL10WH — [example config](esphome/example-legrand-switch.yaml)
* Dimmer: WWMRL51WH — [example config](esphome/example-legrand-dimmer.yaml)

## Getting Started

> Re-read the safety warning above before opening any device. All of the steps
> below assume the device is disconnected from mains power.

### Repository layout

| Path | Contents |
|------|----------|
| `esphome/example-*.yaml` | Per-device configs — start from one of these |
| `esphome/common/` | Shared device packages the examples include |
| `esphome/components/` | Custom C++ component for the Square D UART protocol |
| [PROTOCOL.md](PROTOCOL.md) | Reverse-engineered protocol notes, pinouts, checksums |

### 1. Set up ESPHome

The quickest path is the included Docker Compose dashboard:

```bash
cp .env.example .env                                   # set dashboard credentials
cp esphome/secrets.yaml.example esphome/secrets.yaml   # set all three secrets
docker compose up                                      # dashboard at http://localhost:6052
```

Any other ESPHome install works too — the configs have no dashboard-specific
requirements.

### 2. Build a config for your device

Copy the `example-*.yaml` that matches your model and set the `name` /
`friendly_name` substitutions. The shipped configs contain no Wi-Fi
credentials: after flashing, the device starts a fallback access point and you
provision Wi-Fi through the captive portal. If you prefer to bake credentials
in, add a `wifi:` block with `ssid`/`password` to your config. The Square D devices
include an HLW8012 power sensor; the calibration values in the examples are
from the author's units and are worth recalibrating for yours (see the notes in
each example). Validate with:

```bash
esphome config esphome/<your-config>.yaml
```

### 3. Flash

This flashes the replacement ESP32, not the device's original module (see
[Hardware modification required](#hardware-modification-required)). The first
flash must be done over the ESP32's serial pins. **Never connect a USB-serial
adapter while the device has any connection to mains** — bench-power the board
from an isolated 3.3 V supply. The GPIO/UART assignments for each device are
documented in [PROTOCOL.md](PROTOCOL.md) and the `esphome/common/*/*.yaml`
substitutions. After the first flash, updates work over the air.

### 4. Adopt in Home Assistant

Home Assistant discovers ESPHome devices automatically; when prompted, enter
the `api_encryption_key` from your `secrets.yaml`.

### ESPHome version compatibility

The components are tested against **ESPHome 2026.7.4**. Custom C++ components
track ESPHome internals, which change between releases — older or newer
ESPHome versions may need adjustments. CI validates and compiles the examples
against the latest ESPHome release weekly, so a green CI run is the quickest
compatibility check.

## License
Licensed under the Apache 2.0 License — see [LICENSE](LICENSE).
