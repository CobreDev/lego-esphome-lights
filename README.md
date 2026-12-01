# lego-esphome-lights

Lights for LEGO sets, controlled from Home Assistant. An ESP32-C3 runs
ESPHome and drives up to 16 LEDs through an Adafruit AW9523. No resistors
needed.

<p align="center">
  <img src="docs/photos/porsche-front.jpg" width="49%" alt="LEGO 42224 Porsche, front, lights on">
  <img src="docs/photos/porsche-rear.jpg" width="49%" alt="LEGO 42224 Porsche, rear, tail bar on">
</p>

The first build is the LEGO Technic 42224 Porsche
([`sets/42224-porsche`](sets/42224-porsche)). To light a different set,
start from [`templates/new-set.yaml`](templates/new-set.yaml).

Not affiliated with the LEGO Group.

## How it works

The AW9523 has a constant-current LED mode: each pin sinks a set current
(0–37 mA, 256 steps), so LEDs connect directly with no resistors. It dims
by changing current rather than PWM, so it doesn't flicker on camera.

ESPHome doesn't support that mode, so this repo includes a small custom
component, [`aw9523_led`](components/aw9523_led).

## Parts

| Part | Link |
|---|---|
| ESP32-C3 Zero | [AliExpress](https://www.aliexpress.us/item/3256806984814685.html) |
| Adafruit AW9523 breakout (4886) | [Adafruit](https://www.adafruit.com/product/4886) |
| Pre-wired 0805 LEDs (15 mA typical, 20 mA max) | [AliExpress](https://www.aliexpress.us/item/3256807259561688.html) |
| STEMMA QT / JST-SH 1.0 mm pigtail | [AliExpress](https://www.aliexpress.us/item/3256807570028639.html) |

Optional:

| Part | Notes |
|---|---|
| Flexible LED filament | Used for the Porsche's tail bar. [AliExpress](https://www.aliexpress.us/item/3256812716296898.html) |
| Wire, various lengths | 28–30 AWG silicone, for extending LED leads |
| Heat shrink | For insulating solder joints |

Tools: soldering iron, multimeter, CR2032 coin cell.

Listings change, so buy by spec.

## Wiring

![Wiring diagram](docs/wiring.svg)

- ESP32 to AW9523: plug a STEMMA QT pigtail into either QT port on the
  AW9523 and solder the other end to the C3: VIN → 3V3, GND → GND,
  SDA → GPIO 5, SCL → GPIO 6. (The VIN/GND/SDA/SCL header pads work too.)
- Each LED: anode (+) to a VIN pad, cathode (−) to its own pin. There's a
  VIN pad next to every pin.
- One LED per pin. Don't put LEDs in parallel on a pin. Anodes can share a
  wire.
- VIN goes to 3V3, not 5V.
- Avoid GPIO 2, 8, 9 (strapping) and 10 (onboard LED) on the C3 Zero.

Porsche pin map:

| Light | Pins |
|---|---|
| Left headlight (4 white) | 1, 2, 3, 4 |
| Right headlight (4 white) | 0, 11, 10, 9 |
| ID lights (amber) | 5 left, 6 right |
| Tail bar (red filament) | 8 |

Check your pigtail with a multimeter before soldering. The one used here
didn't follow the usual colors: yellow was VIN, green GND, red SDA, black
SCL.

## Build steps

### 1. Check the LEDs

Touch each LED to a CR2032 coin cell to find the anode, and mark it.

### 2. Test the wiring (optional)

[`arduino/pin_walk_test`](arduino/pin_walk_test) lights each pin in turn
and prints the pin number.

1. Install the **Adafruit AW9523** library.
2. Board: **ESP32C3 Dev Module**, with **USB CDC On Boot** enabled.
3. Upload and open Serial Monitor at 115200.

If an LED doesn't light, it's probably backwards.

### 3. Flash ESPHome

1. Copy your set's YAML into ESPHome (in Home Assistant: `/config/esphome/`).
2. Add the secrets from [`secrets.example.yaml`](secrets.example.yaml).
   Generate the API key on the [ESPHome API page](https://esphome.io/components/api/).
3. Install over USB the first time. After that, install wirelessly.

If the build fails with exit code 137, the machine ran out of memory.
Limit compile jobs or build on a computer with more RAM.

### 4. Add to Home Assistant

Home Assistant will discover the device. Add it with the API key.

If you assign the device to an area, Home Assistant may add the area to the
entity IDs. Rename them if you want them to match the example dashboard.

## Current limits

255 is about 37 mA. Each light group has a cap in the YAML so Home
Assistant can't overdrive it.

| Cap | Current | Used for |
|---|---|---|
| 0.39 | ~15 mA | White and amber LEDs |
| 0.35 | ~13 mA | Tail light |
| 1.0 | ~37 mA | Brake |

Use your LEDs' ratings. If unsure, start at 0.25.

White LEDs need about 3 V, so on 3.3 V they may not reach full current.
They're still bright enough for a model.

## Porsche example

[`sets/42224-porsche`](sets/42224-porsche):

- `porsche-lights.yaml`: ESPHome config
- `dashboard-card.yaml`: dashboard card (needs [Mushroom](https://github.com/piitaya/lovelace-mushroom))
- `demo-script.yaml`: fades the lights on one at a time
- `arduino/`: test sketches

Entities: Headlights, ID lights, Tail light, Brake, Flash headlights, plus
settings for the flash pattern and ID light mode. Pattern settings are
saved on the device and change without reflashing.

Flash styles:

- **Race dip:** lights stay on and dim briefly, like GT race cars at night.
- **Pass flash:** pulses to full brightness.

## Your own set

Copy [`templates/new-set.yaml`](templates/new-set.yaml), then set the pins
and caps. It includes a steady light group and a strobe group. Copy a
group to add more.

Pull requests for new sets are welcome.

## Component config

```yaml
external_components:
  - source: github://CobreDev/lego-esphome-lights
    components: [aw9523_led]

aw9523_led:
  id: aw
  address: 0x58        # default
  current_limit: 100   # optional: 100, 75, 50 or 25 (%)

output:
  - platform: aw9523_led
    id: my_led
    pin: 3             # 0–15
```

For more than one board, give each its own address and `id`, and set
`aw9523_id` on the outputs.

## Troubleshooting

| Problem | Fix |
|---|---|
| AW9523 not found | Check power, GND, and SDA/SCL (try swapping) |
| One LED dark | LED is backwards |
| Build fails, exit 137 | Out of memory |
| `Secret not defined` | Use the exact secret name shown in ESPHome |
| Wireless install stalls | Stop and retry, or use USB |
| "Entity not found" on dashboard | Check entity IDs in Developer Tools → States |

## License

[MIT](LICENSE)
