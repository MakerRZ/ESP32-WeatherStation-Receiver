# Bresser 7-in-1

Receives the outdoor unit of a Bresser 7-in-1 weather station with an ESP32-C3
and a CC1101 and sends the values to Home Assistant via WiFi.

**Sensors:** temperature, humidity, wind speed, wind gust, wind direction, rain
total, UV index, illuminance, battery, RSSI, link quality, frequency offset

## Compatible stations

| Station | Status |
|---------|--------|
| Bresser WLAN ClearView with 7-in-1 sensor | Received |
| Other Bresser stations with a 7-in-1 sensor | Should work, not tested |
| Bresser 3-in-1 and 8-in-1 sensors | Use the same protocol, not tested. The 3-in-1 has no wind and light values, the globe temperature of the 8-in-1 is not decoded |

This is not the decoder for the [Vevor 7-in-1](../Vevor7in1/readme.md).


## Usage

1. Wire the CC1101 as shown in the [main readme](../../README.md#wiring). Use a
   module and antenna for 868 MHz.
2. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with [`Bresser7in1.yml`](Bresser7in1.yml). The decoder is downloaded from
   this repository automatically.
3. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
4. Flash the ESP32-C3 and open the log. Every telegram appears with the station
   ID and its values:

   ```text
   [bresser7in1]: Station ID 0x1E0F, -85.0 dBm, LQI 20, offset 3.0 kHz
   [bresser7in1]:   temperature 21.7 °C
   [bresser7in1]:   humidity 62 %
   ```

5. Enter the ID from the log as `station_id` to ignore neighbouring stations.
   This also prevents rare wrong values caused by a 6-in-1 station nearby.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No values in the log | Check wiring, antenna and `frequency`. Set `log_level` to `DEBUG` to see ignored packets as well |
| Only `Noise, other device or damaged packet` with `DEBUG` | The station is not received or uses another protocol, see [Compatible stations](#compatible-stations). Move the receiver closer to the station |
| `offset` in the log constantly far from 0 kHz | Add the offset to `frequency`, subtract it if it is negative |
| No values after a battery change | The station ID may have changed. Set `station_id` to `0` and check the log |

## Good to know

- Bresser air quality sensors use the same protocol and are ignored.
- Wind speed is sent in m/s. You can change the unit in Home Assistant.
- Rain is a running total. The outdoor unit does not send air pressure.

## Test status

- [x] Packets received and decoded from a real station (Bresser WLAN ClearView,
      with the same decoder in a combined receiver)
- [x] Recorded telegrams from the rtl_433 project are decoded correctly
- [ ] Values match the display, including wind, rain and light
- [ ] Runs for 24 hours without interruption


## License

The decoder in `components/bresser7in1_decoder` is ported from
[rtl_433](https://github.com/merbanan/rtl_433) and licensed under
GPL-2.0-or-later, see the `COPYING` file in that folder.
