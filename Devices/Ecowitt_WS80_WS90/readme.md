# Ecowitt / Fine Offset WS80 and WS90 (Wittboy)

> **Experimental, not yet tested with a real station.**

Receives the Ecowitt WS80 and WS90 (Wittboy) outdoor units with an ESP32-C3 and
a CC1101 and sends the values to Home Assistant via WiFi. Both are made by Fine
Offset. One configuration works for both models.

| Sensor | WS80 | WS90 |
|--------|:----:|:----:|
| Temperature, humidity | yes | yes |
| Wind speed, wind gust, wind direction | yes | yes |
| UV index, illuminance | yes | yes |
| Battery level, battery voltage | yes | yes |
| Rain total | no | yes |
| Pressure | no | only with built-in barometer |
| RSSI, frequency offset | only with `packet_length: "18"` | yes |

## Usage

1. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with
   [`Ecowitt_WS80_WS90.yml`](Ecowitt_WS80_WS90.yml). The decoder is downloaded
   from this repository automatically.
2. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
3. Flash the ESP32-C3 and open the log. The station sends every few seconds.
4. Enter the ID from the log as `station_id` to ignore neighbouring stations.
   This is required if several stations are in range, otherwise their values mix.

If your WS90 has a barometer, remove the `#` in front of `pressure` in the YAML.

## WS80 only: packet length

The WS90 sends 32 bytes, the WS80 only 18. With the default `packet_length: "32"`
the CC1101 receives both, and the decoder ignores the noise after a WS80 packet.
RSSI and frequency offset are read at the end of the reception. For a WS80 they
would describe noise, so they are not reported.

If you only have a WS80, set `packet_length` to `"18"`. A WS90 is not received
with this setting.

## Correct the frequency

Every station and every CC1101 module is slightly off. The default is 868.3 MHz.

1. For a WS80, set `packet_length` to `"18"` first.
2. Read `offset` in the log over several packets.
3. If it is constantly far from 0 kHz (more than about 20 kHz), add it to
   `frequency`. Example: 868.3 MHz and `offset 40.0 kHz` give `868.34MHz`.
   Subtract it if it is negative.
4. Flash again. The offset should now be close to 0 kHz.

If no packet arrives at all, try 868.35MHz and 868.25MHz.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No packets | Check wiring and `frequency` |
| `offset` in the log far from 0 kHz | See "Correct the frequency" |
| Many `Checksum mismatch` lines | Improve antenna or position |
| `packet_length is too short` | Set `packet_length` to `"32"` |
| Values jump back and forth | Several stations in range, set `station_id` |

A few `Noise or other device` lines are normal. Rain is a running total.

## Test status

- [x] Decoder matches rtl_433 for its WS80 and WS90 test recordings
- [x] Corrupted packets are rejected
- [x] YAML validated with ESPHome 2026.12.2
- [ ] Complete firmware build
- [ ] Packets received from a real WS80
- [ ] Packets received from a real WS90
- [ ] Values match the console, including wind and rain

## License

The decoder in `components/ws80_ws90_decoder` is ported from
[rtl_433](https://github.com/merbanan/rtl_433) and licensed under
GPL-2.0-or-later, see the `COPYING` file in that folder.
