# Fine Offset WH1080 / WH3080

**Status: experimental, not yet tested with a real station.**

Receives the outdoor unit of a Fine Offset WH1080 or WH3080 with an ESP32-C3 and
a CC1101 and sends the values to Home Assistant via WiFi. The same station is
sold as Froggit WH1080, PCE-FWS 20, Watson W-8681, Digitech XC0348 and Elecsa
AstroTouch 6975.

**Sensors:** temperature, humidity, wind speed, wind gust, wind direction, rain
total, battery. WH3080 only: UV index, illuminance. FSK only: RSSI, frequency
offset

## Which file?

The station exists in two radio versions that look the same from outside. Start
with OOK. If nothing arrives within five minutes, try FSK.

| File | Radio | ESPHome |
|------|-------|---------|
| [`FineOffset_WH1080_OOK.yml`](FineOffset_WH1080_OOK.yml) | OOK | 2026.9.0 or newer |
| [`FineOffset_WH1080_FSK.yml`](FineOffset_WH1080_FSK.yml) | FSK | 2026.9.0 or newer |

## Usage

1. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with
   one of the files above. The decoder is downloaded from this repository
   automatically.
2. Set `frequency`: 868.25 MHz (Europe), 915 MHz (USA) or 433.92 MHz. Use a
   CC1101 module and antenna for that band.
3. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
4. Flash the ESP32-C3 and open the log. The station sends about every 48 seconds.
5. Enter the ID from the log as `station_id` to ignore neighbouring stations.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No `Raw:` lines | Try the other radio version, then small frequency steps, e.g. 868.2 or 868.3 MHz |
| `Damaged telegram` lines (OOK) | The station is heard, but weak: improve the antenna or adjust `frequency` |
| Many `Noise or other device` lines (FSK) | A few are normal, otherwise adjust `frequency` |
| No values after a battery change | The station may have a new ID, update `station_id` |

## Good to know

- Around every even full hour the station pauses for a few minutes to receive the
  DCF77 time signal. After that it sends only the time for a while.
- Rain is a running total in steps of 0.3 mm.
- The outdoor unit does not send air pressure. The sensor is in the console.
- WH3080: UV index and light come from a sensor with its own ID. Enable both
  sensors in the YAML.

## Test status

- [x] OOK: 55 recordings of real stations decoded, same values as rtl_433
- [x] FSK: telegrams from real recordings decoded correctly
- [ ] Packets received and decoded from a real station
- [ ] Values match the console
- [ ] Runs for 24 hours without interruption

## License

The decoder in `components/wh1080_decoder` is ported from
[rtl_433](https://github.com/merbanan/rtl_433) and licensed under
GPL-2.0-or-later, see the `COPYING` file in that folder.
