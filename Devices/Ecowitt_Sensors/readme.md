# Ecowitt / Fine Offset sensors

> **Experimental.** Reception and decoding work with a real WH65 station
> (868 MHz). All other types are only checked against rtl_433 recordings.

Receives several Ecowitt radio sensors at the same time with one ESP32-C3 and one
CC1101 and sends the values to Home Assistant via WiFi. No Ecowitt gateway or
console is needed. The same sensors sold by Froggit, Misol, Ambient Weather and
others should work as well.

## Which configuration?

| You have | Use |
|----------|-----|
| Only a WS-2902 / WH65 / WS69 / WH24 station | [WS2902](../AmbientWeather_WS2902/readme.md), sensors are ready to use, shows RSSI |
| Only a WS80 or WS90 station | [WS80 / WS90](../Ecowitt_WS80_WS90/readme.md), sensors are ready to use |
| Other Ecowitt sensors, or several at once | this configuration |

## Usage

1. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with
   [`Ecowitt_Sensors.yml`](Ecowitt_Sensors.yml). The decoder is downloaded from
   this repository automatically.
2. Set `frequency`: 868.35 MHz (Europe), 915 MHz (USA) or 433.92 MHz.
3. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
4. Flash the ESP32-C3 and open the log. Every sensor in range appears with its
   type and ID:

   ```
   WH65, ID 0x3C (not in devices)
   ```

5. Enter your sensors under `devices` and flash again. Without this step nothing
   appears in Home Assistant. Example:

   ```yaml
     devices:
       - type: WH65
         sensor_id: 0x3C
         temperature:
           name: Outdoor Temperature
         humidity:
           name: Outdoor Humidity
         rain:
           name: Rain Total
   ```

`sensor_id` can be left out if there is only one sensor of that type in range.
WH31 and WH55 can be selected by `channel` instead.

## Supported sensors

| Type | Sensor | Values |
|------|--------|--------|
| `WS90` | Weather station (Wittboy) | temperature, humidity, pressure\*, wind_speed, wind_gust, wind_direction, rain, raining, uv_index, illuminance, battery_voltage |
| `WS85` | Wind and rain | wind_speed, wind_gust, wind_direction, rain, raining, battery_voltage |
| `WS80` | Weather station | temperature, humidity, wind_speed, wind_gust, wind_direction, uv_index, illuminance, battery_voltage |
| `WS68` | Wind and light | wind_speed, wind_gust, wind_direction, uv_index, illuminance |
| `WH65` | Weather station, also WS69 and WS-2902 | temperature, humidity, wind_speed, wind_gust, wind_direction, rain, uv_index, illuminance, battery_low |
| `WH24` | Older version of WH65, other wind and rain scale | same as WH65 |
| `WH40`, `WN20` | Rain gauge | rain, battery_voltage |
| `WH31` | Room sensor, 8 channels, also WH31B | temperature, humidity, battery_low |
| `WH25` | Indoor sensor, also WH32B | temperature, humidity, pressure, battery_low |
| `WH32` | Outdoor sensor | temperature, humidity, battery_low |
| `WN34` | Soil and water temperature, also WN38 | temperature, battery_voltage |
| `WN35` | Leaf wetness | leaf_wetness, battery_voltage |
| `WH51` | Soil moisture | moisture, moisture_raw, battery_voltage |
| `WH52` | Soil moisture and conductivity | temperature, moisture, moisture_raw, conductivity, battery_voltage |
| `WH41`, `WH43` | Particulate matter | pm2_5, pm10, battery_low |
| `WH45` | Air quality | temperature, humidity, co2, pm2_5, pm10, battery_low |
| `WH46` | Air quality | same as WH45, plus pm1, pm4 |
| `WH57` | Lightning | lightning_distance, lightning_count, battery_low |
| `WH55` | Water leak, 4 channels | leak_raw, battery_low |
| `LDS01` | Laser distance, also WH54 | distance |

`rssi` and `frequency_offset` are only available for the WS90. The CC1101 reads
them after 32 bytes, and all other sensors have stopped sending by then.

\* only if the station has a barometer

Not supported: WH53 and other sensors that use OOK instead of FSK.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No sensor appears | Wait 10 minutes, some sensors send rarely. Check wiring and `frequency`. Set `log_level` to `VERBOSE` |
| `Checksum mismatch` every time a sensor sends | Weak signal or wrong `frequency`, try steps of 0.05 MHz |
| `Unknown family` every time a sensor sends | Sensor type is not supported yet. Open an issue with the raw data |
| WH65 wind and rain do not match the console | Use type `WH24` |
| No values after a battery change | Some sensors get a new ID, check the log |

`Unknown family` and `Checksum mismatch` are only shown with `VERBOSE`. A few of
these lines are normal noise.

## Good to know

- Rain is a running total. Use a `utility_meter` in Home Assistant for daily values.
- Pressure is the absolute pressure at the sensor, not reduced to sea level.
- `leak_raw` is the raw measurement of the WH55. The value at which the console
  reports a leak is not known, so do not rely on it as an alarm.

## Test status

- [x] Decoded values match rtl_433 for all sensor types
- [x] YAML validated with ESPHome 2026.12.2
- [x] Packets received and decoded from a real WH65 (868 MHz, USB version)
- [ ] Complete firmware build of this WiFi configuration
- [ ] Packets received from other sensor types
- [ ] Values match the console, including wind and rain (WH65 or WH24)
- [ ] Runs for 24 hours without interruption

## License

The decoder in `components/ecowitt_decoder` is ported from
[rtl_433](https://github.com/merbanan/rtl_433) and licensed under
GPL-2.0-or-later, see the `COPYING` file in that folder.
