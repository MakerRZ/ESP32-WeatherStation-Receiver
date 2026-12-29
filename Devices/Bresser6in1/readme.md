# Bresser 6-in-1

Receives the outdoor unit of the Bresser 6-in-1 weather station with an ESP32-C3
and a CC1101 and sends the values to Home Assistant via WiFi.

**Sensors:** temperature, humidity, wind speed, wind gust, wind direction, rain
total, UV index, battery, RSSI, link quality, frequency offset, time of the last
telegram

## Which file?

| File | Adds |
|------|------|
| [`Bresser6in1_plainsensor.yml`](Bresser6in1_plainsensor.yml) | Sensor values only |
| [`Bresser6in1_dewpoint.yml`](Bresser6in1_dewpoint.yml) | Dew point |
| [`Bresser6in1_dewpoint_rainfall.yml`](Bresser6in1_dewpoint_rainfall.yml) | Dew point and daily rainfall |
| [`Bresser6in1_station_filter.yml`](Bresser6in1_station_filter.yml) | Filter for the station ID, see [below](#station-filter) |

## Usage

1. Wire the CC1101 as shown in the [main readme](../../README.md#wiring). Use a
   module and antenna for 868 MHz.
2. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with one of the files above. The decoder is downloaded from
   this repository automatically.
3. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
4. Flash the ESP32-C3 and open the log. Every telegram of the station
   appears with its values, followed by a `bresser_rx` line with RSSI, LQI and
   offset. Temperature and rain are sent in turns:

   ```text
   [bresser]: Station ID 0x188002C3, wind 4.0 m/s, gust 5.7 m/s, 276°
   [bresser]: 11.8 °C, 81 %, battery ok
   [bresser]: UV index 0.0
   [bresser_rx]: RSSI: -85.0 dBm | LQI: 20 | Offset: 3000 Hz
   ```

## Set your time zone

The configurations are set to `Europe/Berlin`. Change `timezone` to match where
you live, see this [list of time zones](https://en.wikipedia.org/wiki/List_of_tz_database_time_zones):

```yaml
time:
  - platform: sntp
    timezone: Europe/Berlin   # change to your location, e.g. Europe/London
```

The time zone is used for the time of the last telegram and decides when the
daily rainfall is reset. Outside Germany, you can also replace `de.pool.ntp.org`
with a time server for your country.

## Station filter

`Bresser6in1_station_filter.yml` uses its own decoder, `bresser6in1_decoder`.
Enter the ID from the log as `station_id`, and all other stations are ignored:

```yaml
substitutions:
  station_id: "0x188002C3"   # 0 accepts every station
```

Sensors you do not need can be removed from the YAML. The entities have
different names than in the other files, so Home Assistant creates new ones if
you switch. The time of the last telegram is not included.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No values in the log | Check wiring, antenna and `frequency`. Set the logger to `level: DEBUG` to see ignored packets as well |
| Only `Noise or damaged packet` with `DEBUG` | The station is not received. Move the receiver closer to the station, improve the antenna |
| `Offset` in the log constantly far from 0 Hz | Add the offset to `frequency`, subtract it if it is negative |
| Values jump back and forth | A second Bresser station may be in range, see below |

## Good to know

- Only `Bresser6in1_station_filter.yml` has a filter for the station ID. With the
  other files, the values of a neighbour's station are shown as well.
- RSSI, link quality, frequency offset and "Last Telegram Received" are only
  updated by telegrams of a Bresser station, not by noise.
- Wind speed is sent in m/s. You can change the unit in Home Assistant.
- Rain total is a running total. Daily rainfall starts at 0 on the first start
  and is reset at midnight. It is not reset if the ESP32 is off at midnight.
- If the rain total of the station restarts, for example after a battery change,
  daily rainfall can stay at 0 until the next midnight.
- The outdoor unit does not send air pressure.

## License

The decoders in `components` are ported from
[rtl_433](https://github.com/merbanan/rtl_433) and licensed under
GPL-2.0-or-later, see the `COPYING` file in their folders.
