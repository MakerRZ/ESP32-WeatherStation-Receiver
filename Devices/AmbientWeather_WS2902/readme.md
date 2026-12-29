# Ambient Weather WS-2902 (Fine Offset WH24/WH65/WS69)

Receives the outdoor unit of the Ambient Weather WS-2902 with an ESP32-C3 and a
CC1101 and sends the values to Home Assistant via WiFi. The outdoor unit is made
by Fine Offset. Other stations with a WH24, WH65 or WS69 outdoor unit should
work as well, see [Compatible stations](#compatible-stations).

**Sensors:** temperature, humidity, wind speed, wind gust, wind direction, rain
total, UV index, illuminance, battery, RSSI, frequency offset

## Compatible stations

These stations are sold with a WH65, WS69 or WH24 outdoor unit, or use the same
radio protocol, and should work with this receiver. The list is based on public sources, **not on own tests**, and is
not complete.

| Brand | Stations with display |
|-------|-----------------------|
| Ambient Weather | WS-2902A (other WS-2902 versions very likely), WS-2000, WS-1900, WS-1500 |
| Ecowitt | WS2910 / WH2910, WS2320E, HP2551, HP2561, WN1980 |
| Froggit | WH3000SE, WH4000SE, HP1000SE Pro, HP2000, WH5000 |
| Fine Offset | WH2900, WH2350, HP1000, WH2310 / WH4000 |
| Sainlogic | WS3500 |
| Aercus Instruments | WeatherMaster HP2550 |
| ELV | WS980WiFi |
| Misol | WS2320 (433 MHz) |

| Brand | Gateway sets without display |
|-------|------------------------------|
| Ecowitt | GW1001, GW1101, GW3002, WS6211 |
| Froggit | DP1500 with WH4000SE, DP3000 Ultra 7-in-1 Y |

**Check the label on the outdoor unit.** Many stations are sold with different
outdoor units, so the station name alone is not enough.

| Letter after the model | Frequency | Example |
|------------------------|-----------|---------|
| A | 868 MHz (Europe) | WH65A |
| B | 915 MHz (USA) | WH65B |
| C or none | 433.92 MHz | WH65C |

Set `frequency` to match, and use a CC1101 module and antenna for that band.

### Not compatible

| Outdoor unit | Used for example by |
|--------------|---------------------|
| WS90 | Ecowitt Wittboy (GW2001), HP2554, Froggit DP2000 Ultra |
| WS80 | Ecowitt HP2553, Froggit HP1000SE Pro Ultrasonic |
| WS68 | Ecowitt HP2552 |
| WN67 | Froggit WH3900 |
| WS85 | Ecowitt / Fine Offset WS85 |
| WH1080, WH3080, WH1050 (older) | Froggit WH1080 and WH3080SE, Watson W-8681, PCE-FWS 20 |
| Other protocol | Froggit WH5500, WH6000 Pro, WH7000 Pro, Sainlogic SA8, WS019T and FT0300 |

Your station works but is not listed? Please open an issue with the station
name and the label of the outdoor unit.

Sources: [wetterstationsforum.info](https://wetterstationsforum.info/wiki/doku.php?id=wiki%3Awetterstationen%3Aecowitt-stationen),
[Ambient Weather FAQ](https://ambientweather.com/faqs/question/tags/tag/WS-2902/),
[rtl_433](https://github.com/merbanan/rtl_433/blob/master/src/devices/fineoffset.c),
[rtl_433_tests](https://github.com/merbanan/rtl_433_tests/tree/master/tests/fineoffset)

## Usage

1. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with
   [`AmbientWeather_WS2902.yml`](AmbientWeather_WS2902.yml). The decoder is
   downloaded from this repository automatically.
2. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
3. Flash the ESP32-C3 and open the log. The station sends about every 16 seconds.
4. Enter the ID from the log as `station_id` to ignore neighbouring stations.
   The ID changes when the batteries are replaced.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No packets | Check wiring and `frequency` |
| `offset` in the log far from 0 kHz | Add the offset to `frequency` |
| Many `Checksum mismatch` lines | Improve antenna or position |
| Wind and rain do not match the console | Set `model` to `WH24` |

A few `Noise or other device` lines are normal. Rain is a running total, and the
outdoor unit does not send air pressure.

## Test status

- [x] Packets received and decoded from a real station (868 MHz)
- [ ] Values match the console, including wind and rain
- [ ] Runs for 24 hours without interruption

## License

The decoder in `components/ws2902_decoder` is ported from
[rtl_433](https://github.com/merbanan/rtl_433) and licensed under
GPL-2.0-or-later, see the `COPYING` file in that folder.
