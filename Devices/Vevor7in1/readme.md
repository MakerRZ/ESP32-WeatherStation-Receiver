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
   weatherstation__encryption_key: "your-key"
   ```

3. Create a new device in the ESPHome Device Builder (2026.9.0 or newer) and
   replace its YAML with one of the files above. The decoder is downloaded from
   this repository automatically.
4. Flash the ESP32-C3 and open the log. The station sends about every 20 seconds.
5. Enter the ID from the log as `station_id` to ignore neighbouring stations. In
   this example the ID is `0x1A2B`:

   ```text
   Station ID 0x1A2B, -71 dBm, LQI 12
   7.6 °C, 78 %, wind 12.6 km/h, gust 18.4 km/h ...
   ```

## Update from a version with `ota_password`

Firmware updates over WiFi are now encrypted with your `weatherstation__encryption_key` instead of being protected by a password. If your ESP32 still runs a version with `ota_password`, updating it over WiFi takes two steps:

1. Keep your old YAML with `password: !secret ota_password` and install it once more with ESPHome 2026.9.0 or newer. The log then shows `Encryption: offered, plaintext accepted`.
2. Switch to the new YAML and install it. The log then shows `Encryption: required`. After that you can delete `ota_password` from your secrets if no other device uses it.

If you flash via USB, you can install the new YAML directly.

The secret `wetterstation__encryption_key` is now called
`weatherstation__encryption_key`. If you used an earlier version, add the new
name to your secrets before you switch to the new YAML, and keep the key itself.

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
| Telegrams are often missing | See [Improve reception](#improve-reception) |
| `RX FIFO overflow` about every 20 seconds, or raw data ending in `00` or `FF` | The CC1101 is not read reliably. Keep `data_rate: 200kHz`, use short wires and check MISO, CSN, 3V3 and GND |
| Frequency offset constantly far from 0 kHz | Add the offset to `frequency`, subtract it if it is negative. The display ends at about ±50.8 kHz, so the real offset can be larger. In that case, change `frequency` in steps of 0.05 MHz until the offset is close to 0. Example: our station showed -50.8 kHz at 868.40 MHz and -4.8 kHz at 868.35 MHz. Only look at telegrams from your station, noise often shows -50.8 kHz as well |
| No values after a battery change | The station may have a new ID, update `station_id` |
| `Rain total dropped to` in the log | A lower rain total was received. The last value is kept until three telegrams confirm the new one |
| `does not match UV index` in the log | This illuminance value was skipped, see below |
| BME280 shows no values | Check SDA and SCL, then try `address: 0x77` |
| ESP32 does not join your WiFi | Check `wifi_ssid` and `wifi_password` in your secrets and flash again via USB |

## Improve reception

Check "Weather Station Signal Strength" in Home Assistant or the dBm value in the
log. Values closer to 0 are better. In our test, telegrams went missing at about
-98 dBm, while all of them arrived at about -93 dBm.

- Use an 868 MHz antenna and make sure it is firmly connected. A straight wire
  should be about 8.2 cm long.
- Place the antenna upright, away from cables, metal, power supplies and the ESP32.
- Move the receiver closer to a window facing the station. Even 20 to 50 cm can
  make a difference.
- Change one thing at a time and wait for a few telegrams before you compare.

A few missing telegrams are not a problem, the next one follows 20 seconds later.
Lines with `Noise or other device, ignored` are normal.

## Good to know

- The BME280 is only read after a weather telegram was received. Without
  reception, the indoor values are not updated either.
- "Weather Telegram Reception" switches off after 6 minutes without a telegram.
- Rain total is a running total. After a battery change it restarts at 0 once
  three telegrams have confirmed it. Set `rain_filter: false` under
  `vevor7in1_decoder` to turn this check off.
- Illuminance is skipped if it does not match the UV index. Set
  `illuminance_filter: false` under `vevor7in1_decoder` to turn this off.
- If the BME280 reads too warm, for example because it sits next to the ESP32,
  correct it with `offset` in the YAML.

## License

The decoder in `components/vevor7in1_decoder` is ported from
[rtl_433](https://github.com/merbanan/rtl_433/blob/master/src/devices/vevor_7in1.c)
and licensed under GPL-2.0-or-later, see the `COPYING` file in that folder.
