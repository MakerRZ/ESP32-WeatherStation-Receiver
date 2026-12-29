# Bresser 5-in-1, 6-in-1 and 7-in-1 combined

Receives Bresser 5-in-1, 6-in-1 and 7-in-1 weather stations at the same time
with one ESP32-C3 and one CC1101.

Use it if you have several Bresser stations, or if you do not know which
protocol your station uses, see
[Not sure which station you have?](#not-sure-which-station-you-have) For a
single station with a known protocol, the decoders for
[5-in-1](../Bresser5in1/readme.md), [6-in-1](../Bresser6in1/readme.md) and
[7-in-1](../Bresser7in1/readme.md) are sufficient.

**Sensors:** temperature, humidity, wind speed, wind gust, wind direction, rain
total, battery, RSSI, link quality, frequency offset; UV index (6-in-1 and
7-in-1), illuminance (7-in-1)

## Which file?

| File | Output |
|------|--------|
| [`BresserMulti.yml`](BresserMulti.yml) | Home Assistant via WiFi |
| [`BresserMulti_no_wifi.yml`](BresserMulti_no_wifi.yml) | JSON on the USB port, without WiFi |

## Usage

1. Wire the CC1101 as shown in the [main readme](../../README.md#wiring). Use a
   module and antenna for 868 MHz.
2. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with one of the files above. The decoder is downloaded from
   this repository automatically.
3. WiFi version only: Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
4. Flash the ESP32-C3 and open the log. In the version without WiFi, set
   `log_level` to `INFO` first. Every telegram appears with the station type,
   the station ID and its values:

   ```text
   [bressermulti]: 6-in-1: station 0x188002C3, type 1, -85.0 dBm, LQI 20, offset 3.0 kHz
   [bressermulti]: 6-in-1: temperature 11.8 °C
   [bressermulti]: 6-in-1: humidity 81 %
   ```

5. Enter the IDs from the log as `station_id_5in1`, `station_id_6in1` or
   `station_id_7in1` to ignore neighbouring stations.
6. Remove the station types you do not have from the YAML. Otherwise their
   entities stay without values in Home Assistant.

One station of each type can be received. Two stations of the same type share
the same entities unless you set a station ID.

## Not sure which station you have?

The name on the box does not always tell you the protocol. Newer Bresser 5-in-1
stations, for example, use the 6-in-1 protocol. You can use this receiver to
find out first, and then switch to the matching decoder:

1. Flash `BresserMulti.yml` as described under [Usage](#usage). Leave all station
   IDs at `0` and do not remove any station type yet.
2. Place the receiver near your outdoor unit, open the log and wait a few
   minutes.
3. Compare temperature, humidity, wind and rain in the log with the display of
   your station. This matters because a neighbour's station may be received as
   well.
4. Note the station type and the station ID in front of the matching values. In
   this example, it is `6-in-1` and `0x188002C3`:

   ```text
   [bressermulti]: 6-in-1: station 0x188002C3, type 1, -85.0 dBm, LQI 20, offset 3.0 kHz
   [bressermulti]: 6-in-1: temperature 11.8 °C
   ```

5. Choose the matching decoder from this repository:

   | Log shows | Decoder |
   |-----------|---------|
   | `5-in-1` | [Bresser 5-in-1](../Bresser5in1/readme.md) |
   | `6-in-1` | [Bresser 6-in-1](../Bresser6in1/readme.md) |
   | `7-in-1` | [Bresser 7-in-1](../Bresser7in1/readme.md) |

6. Create a new device with the YAML of that decoder and flash the ESP32-C3 again
   via USB. The wiring stays the same. If the YAML has a `station_id`, enter the
   ID you noted.
7. Add the new device in Home Assistant and delete the old `Bresser Multi` device.

If no station type appears, see [Troubleshooting](#troubleshooting). Your station
may also use a protocol that this receiver does not support.

## JSON output

The version without WiFi prints one line per telegram at 115200 baud:

```json
{"model":"6in1","temperature":4.3,"humidity":87,"rain":124.5,"wind_speed":1.2,"wind_gust":2.0,"wind_direction":225,"uv_index":0.0,"battery_low":false,"rssi":-71.5}
```

Values that have not been received yet are `null`. Ignore lines that do not
start with `{`. If nothing arrives, set `usb_port` to `UART0`.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No values in the log | Check wiring, antenna and `frequency`. Set `log_level` to `DEBUG` to see ignored packets as well |
| Only `Noise, other device or damaged packet` with `DEBUG` | The station is not received or uses another protocol. Move the receiver closer to the station |
| `offset` in the log constantly far from 0 kHz | Add the offset to `frequency`, subtract it if it is negative |
| No values after a battery change | The station ID may have changed. Set the ID to `0` and check the log |

## Good to know

- Newer Bresser 5-in-1 stations use the 6-in-1 protocol and appear as 6-in-1.
- Other Bresser sensors, such as pool, soil or air quality sensors, are ignored.
- Wind speed is sent in m/s. You can change the unit in Home Assistant.
- Rain is a running total. The outdoor units do not send air pressure.

## Test status

Tested with the previous version of this decoder, before it was moved to this
repository:

- [x] 6-in-1 telegrams received from a real station
- [x] 7-in-1 telegrams received from a real station (Bresser WLAN ClearView)
- [ ] 5-in-1 telegrams received from a real station
- [ ] Files in this folder tested on an ESP32-C3
- [ ] Runs for 24 hours without interruption

## License

The decoder in `components/bressermulti_decoder` is ported from
[rtl_433](https://github.com/merbanan/rtl_433) and licensed under
GPL-2.0-or-later, see the `COPYING` file in that folder.
