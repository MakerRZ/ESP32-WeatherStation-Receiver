# Davis Vantage Pro2 / Pro2 Plus

**Status: experimental, not yet tested with a real station.**

An ESP32-C3 with a CC1101 receives the outdoor unit of a Davis Vantage Pro2 or
Vantage Pro2 Plus and sends the values to Home Assistant via ESPHome. No Davis
console, data logger or cloud required.

The receiver is for the **EU version (868 MHz)**. The station changes its
frequency after every packet, and the receiver follows it across all five
channels.

## Sensors

| Sensor | Unit | Updated about every |
|--------|------|---------------------|
| Wind speed, wind direction | km/h, ° | 10 s |
| Temperature | °C | 10 s |
| Rain total, rain rate | mm, mm/h | 10 s |
| Humidity | % | 50 s |
| Wind gust (10 min) | km/h | 50 s |
| UV index, solar radiation (Plus only) | -, W/m² | 50 s |
| Battery, RSSI, frequency offset, reception | | diagnostics |

## Hardware

| CC1101 | ESP32-C3 |
|--------|----------|
| VCC    | 3V3      |
| GND    | GND      |
| SCK    | GPIO4    |
| MISO   | GPIO5    |
| MOSI   | GPIO2    |
| CSN    | GPIO10   |
| GDO0   | GPIO1    |

Use a CC1101 module and antenna made for 868 MHz.

## Usage

1. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with
   [`Davis_VantagePro2.yml`](Davis_VantagePro2.yml). The
   decoder is downloaded from this repository automatically.
2. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
3. Flash the ESP32-C3 via USB and open the log.

`Transmitter ID 1 found` should appear, usually in less than a minute.

## Troubleshooting

| Log message | What to do |
|-------------|------------|
| `Heard Davis transmitter ID x, configured is ID y` | Set `transmitter_id` to x if it is your station |
| `CC1101 does not respond` | Check the wiring |
| `Transmitter lost, searching again` | Signal too weak, improve antenna or position |
| No log output at all | Set `usb_port` to `UART0` |

## Good to know

- Wind speed is the raw value. The Davis console also corrects it depending on
  the wind direction, so small differences are normal.
- Rain total keeps counting and survives restarts. Use a `utility_meter` in Home
  Assistant for daily values.
- Only one transmitter is received. Vantage Vue, US and other regional versions
  are not supported.

## Test checklist

- [x] Decoder compiles for the ESP32-C3
- [x] Documented Davis packets are decoded correctly
- [ ] Complete firmware with WiFi compiles and boots
- [ ] Packets received from a real station
- [ ] Values match the console
- [ ] Runs for 24 hours without interruption

## Credits

- [kobuki/VPTools](https://github.com/kobuki/VPTools) for the measured EU channels and timing
- [dekay/DavisRFM69](https://github.com/dekay/DavisRFM69/wiki/Message-Protocol) for the protocol documentation
- [lheijst/weewx-rtldavis](https://github.com/lheijst/weewx-rtldavis) for example packets and formulas
- [cmatteri/CC1101-Weather-Receiver](https://github.com/cmatteri/CC1101-Weather-Receiver) for the CC1101 settings
- [Home Assistant community guide](https://community.home-assistant.io/t/guide-direct-davis-vantage-receiver-868mhz-via-esphome-cc1101-no-custom-components/1014474) that started this project

Not affiliated with Davis Instruments.

## License

MIT, see [`LICENSE`](../../LICENSE).
