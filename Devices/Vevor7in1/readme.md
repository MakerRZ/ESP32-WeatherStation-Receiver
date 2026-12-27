# Vevor 7-in-1

Receives the outdoor unit of the Vevor 7-in-1 weather station with an ESP32-C3
and a CC1101 and sends the values to Home Assistant via WiFi. An optional BME280
adds indoor values and air pressure.

**Sensors:** temperature, humidity, wind speed, wind gust, wind direction, rain
total, UV index, illuminance, battery, RSSI, frequency offset, link quality,
reception status, time of the last telegram

## Which file?

| File | Adds |
|------|------|
| [`vevor7in1.yml`](vevor7in1.yml) | Sensor values only |
| [`vevor7in1_BME280.yml`](vevor7in1_BME280.yml) | Indoor temperature, indoor humidity, air pressure |
| [`vevor7in1_BME280_dewpoint.yml`](vevor7in1_BME280_dewpoint.yml) | Same as above, plus indoor and outdoor dew point |

## Usage

1. Wire the CC1101, and the BME280 if you use one, as shown in the
   [main readme](../../README.md#wiring). Use a CC1101 module and antenna for
   868 MHz.
2. Add these entries to your ESPHome secrets:

   ```yaml
   wifi_ssid: "your-wifi-name"
   wifi_password: "your-wifi-password"
   # 32 random bytes in Base64, e.g. from: openssl rand -base64 32
   wetterstation__encryption_key: "your-key"
   ota_password: "your-ota-password"
   # at least 8 characters
   fallback_password: "your-fallback-password"
   ```

3. Create a new device in the ESPHome Device Builder (2026.8.0 or newer) and
   replace its YAML with one of the files above. The decoder is downloaded from
   this repository automatically.
4. Flash the ESP32-C3 and open the log. The station sends about every 20 seconds.
5. Enter the ID from the log as `sensor_id` to ignore neighbouring stations. In
   this example the ID is `0x1A2B`:

   ```text
   [1A2B] T=7.6°C H=78% wind=12.6 (gust 18.4) km/h ...
   ```

## Set your time zone

The configurations are set to `Europe/Berlin`. Change `timezone` to match where
you live, see this [list of time zones](https://en.wikipedia.org/wiki/List_of_tz_database_time_zones):

```yaml
time:
  - platform: sntp
    timezone: Europe/Berlin   # change to your location, e.g. Europe/London
```

The time zone is used for the time of the last telegram. Outside Germany, you can
also replace `de.pool.ntp.org` with a time server for your country.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No telegrams | Check wiring, antenna and `frequency` |
| Frequency offset constantly far from 0 kHz | Add the offset to `frequency`, subtract it if it is negative |
| No values after a battery change | The station may have a new ID, update `sensor_id` |
| `Impossible rain count` in the log | The station sent a wrong value. The last good value is kept |
| BME280 shows no values | Check SDA and SCL, then try `address: 0x77` |
| ESP32 does not join your WiFi | Connect to the WiFi "Weather Station Fallback" and enter the credentials there |

## Good to know

- The BME280 is only read after a weather telegram was received. Without
  reception, the indoor values are not updated either.
- "Weather Telegram Reception" switches off after 6 minutes without a telegram.
- Rain total is a running total. After a battery change it restarts at 0 once
  three telegrams have confirmed it.
- Illuminance is skipped if it does not match the UV index. Set
  `illuminance_filter: false` under `vevor_decoder` to turn this off.
- If the BME280 reads too warm, for example because it sits next to the ESP32,
  correct it with `offset` in the YAML.

## Credits

The decoder is based on [parrel/esphome-vevor-7in1](https://github.com/parrel/esphome-vevor-7in1).
