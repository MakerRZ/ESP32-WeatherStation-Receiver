# A custom weather station receiver based on an ESP32 chip

## Introduction
Having a own weather station outside is great. The current weather readings are shown neatly on an indoor display. So far, so good!
But isn’t that a bit boring?   

Wouldn't it be great to 
- integrate weather data into your own smart home (e.g., Home Assistant)?
- Or to use the weather data as an MQTT payload?
- Or even to send the weather data to your own Zigbee or Thread network?

And all of that without a third-party cloud service — and at no extra cost? That would be so awesome!

This project was launched to address this challenge.

## Project Overview
Many, if not all, weather stations transmit weather data via radio waves. These signals are broadcast, and any compatible receiver can pick them up. This allows the data to be displayed, for example, on an indoor screen. 

To use the weather data in a different way, you’ll need to build your own receiver. There are various approaches to this, but this project aims to use the data in a smart home setup. To make this accessible even to less experienced hobbyists, the project is designed to be as simple and inexpensive as possible.   

<img width="1242" height="589" alt="Project01" src="https://github.com/user-attachments/assets/a9864d89-8fa9-4f1a-88d0-481c7845dbb2" />

By the end of 2026, a custom receiver can be built for a few specific weather stations:

- Bresser 5-in-1 (older protocol), experimental ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/Bresser5in1/readme.md))
- Bresser 6-in-1 ([info](https://www.bresser.com/p/bresser-wi-fi-colour-weather-station-with-5-in-1-professional-sensor-7002580))
- Bresser 7-in-1 (e.g. WLAN ClearView) ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/Bresser7in1/readme.md))
- Bresser 5-in-1, 6-in-1 and 7-in-1 combined in one receiver ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/BresserMulti/readme.md))
- Davis Vantage Pro2 / Pro2 Plus (EU version, 868 MHz), experimental ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/Davis_VantagePro2/readme.md))
- Ecowitt / Fine Offset sensors (e.g. WH31, WH40, WH51, also several at once); experimental ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/Ecowitt_Sensors/readme.md))
- Ecowitt / Fine Offset WS80 and WS90 (Wittboy), experimental ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/Ecowitt_WS80_WS90/readme.md))
- Fine Offset 7-in-1 outdoor sensor / WS2902 ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/AmbientWeather_WS2902/readme.md)). Should work with:
  - Ambient Weather WS-2902
  - Ecowitt WS2910
  - ELV WS980WiFi
  - Fine Offset WH24 / WH65 / WS69
  - Froggit WH3000SE / WH4000SE
  - Sainlogic WS3500
  - and more. See the [full list](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/AmbientWeather_WS2902/readme.md#compatible-stations)
- Fine Offset WH1080 / WH3080 (e.g. Froggit WH1080), experimental ([info](https://github.com/MakerRZ/ESP32-WeatherStation-Receiver/blob/main/Devices/FineOffset_WH1080/readme.md))
- Infactory Wireless Sensor Wetterstation (sold in Germany by [Pearl](https://www.pearl.de/a-NC3982-3041.shtml))
- Vevor 7-in-1 ([info](https://www.vevor.com/weather-station-c_12074/vevor-7-in-1-wi-fi-weather-station-7-5-in-color-display-home-weather-station-indoor-outdoor-with-solar-wireless-outdoor-sensor-alarm-alerts-for-temperature-humidity-wind-speed-direction-rain-p_010918829979))

(More may follow)

## Basic Requirements
- Your own weather station (see above)
- A basic understanding of how to use ESPhome ([more info](https://esphome.io/))
- A desire to tinker and solder

# Shopping list
| Part | Notes |
|------|-------|
| ESP32 | All configurations are written for an ESP32-C3 (`esp32-c3-devkitm-1`). We've had good results with a Lolin ESP32-C3. Other ESP32 boards should work, but you have to adapt `board` and the pins. If you plan to use Zigbee or Thread, you'll need an ESP32-C6. |
| CC1101 radio module | Module and antenna must match the frequency of your station, see [Choose your configuration](#choose-your-configuration). |
| Pitch adapter board (recommended) | 2.00 mm to 2.54 mm, 8 pins in a single row. Only for the green, square CC1101 modules, see [Soldering](#soldering). |
| BME280 (optional) | Measures indoor temperature, humidity and air pressure. Only used by two of the Vevor configurations. |
| Jumper wires, USB data cable | A charge-only USB cable does not work for flashing. |

# Soldering
Whether you need to solder the CC1101 depends on the type of your module:

| CC1101 module | Typical connection | Adapter board |
|---------------|--------------------|---------------|
| **Green, square** | 8 pins in a single row, 2.00 mm pitch | Recommended |
| **Blue, elongated** | Usually a 2x4 pin header, 2.54 mm pitch | Not needed, plug the jumper wires directly onto the header |

Designs vary, so check the pitch and the number of pins of your module before you order parts.

### Recommended for green modules: use an adapter board

Standard pin headers and breadboards have a pitch of 2.54 mm, so the green modules do not fit. A small adapter board from **2.00 mm to 2.54 mm (8 pins, single row)** solves this, and you don't have to solder wires to the tiny pins of the module.

![Adapter board from 2.00 mm to 2.54 mm pitch](images/pitch-adapter.svg)

1. Solder the CC1101 module to the 2.00 mm side, for example with a 2.00 mm pin header.
2. Solder a standard 2.54 mm pin header to the other side.
3. Put the adapter on a breadboard or connect it with jumper wires.

The adapter is wired straight through: pin 1 goes to pin 1, pin 2 to pin 2, and so on. The square pad marks pin 1. These numbers are not signal names, so always follow the labels of your CC1101 module. The adapter does not convert the voltage either, the module still needs 3.3 V.

### Without an adapter board

1. Solder a matching 2.00 mm pin header to the CC1101 module first.
2. Then solder the jumper wires directly to the longer legs of the pin header.
3. Insulate every soldered wire, for example with heat shrink tubing, so that neighbouring pins cannot touch.

### Before you connect power

Check for short circuits, especially between VCC and GND. Do not plug a blue module with a 2x4 pin header straight into a breadboard: pins facing each other can end up in the same row and be shorted.

Take your time, and get some help if you have little soldering experience.

> **Tip:** Many modules sold online are made for 433 MHz. Most stations in this project need a module **and** an antenna for 868 MHz, see [Choose your configuration](#choose-your-configuration).

# Wiring
All configurations in `Devices` use the same pins.

### CC1101 (required)

| CC1101 | ESP32-C3 |
|--------|----------|
| VCC    | 3V3      |
| GND    | GND      |
| SCK    | GPIO4    |
| MISO   | GPIO5    |
| MOSI   | GPIO2    |
| CSN    | GPIO10   |
| GDO0   | GPIO1    |

GDO2 is not used and stays unconnected.

> **Important:** The CC1101 runs on 3.3 V. Connecting it to 5 V can destroy the module.
> The pin order differs between modules, so follow the labels or the datasheet of your module, not photos.

### BME280 (optional)

| BME280 | ESP32-C3 |
|--------|----------|
| VCC / VIN | 3V3   |
| GND    | GND      |
| SDA    | GPIO8    |
| SCL    | GPIO6    |

The configurations expect the I2C address `0x76`. Some modules use `0x77`. In that case, change `address` in the YAML.

# Installation

### Choose your configuration

| Station | Configuration | Frequency |
|---------|---------------|-----------|
| Bresser 6-in-1 | [Guide](Devices/Bresser6in1/readme.md), [Basic](Devices/Bresser6in1/Bresser6in1_plainsensor.yml), [with dew point](Devices/Bresser6in1/Bresser6in1_dewpoint.yml), [with dew point and rainfall](Devices/Bresser6in1/Bresser6in1_dewpoint_rainfall.yml), [with station filter](Devices/Bresser6in1/Bresser6in1_station_filter.yml) | 868 MHz |
| Bresser 7-in-1 | [Guide](Devices/Bresser7in1/readme.md), [Basic](Devices/Bresser7in1/Bresser7in1.yml) | 868 MHz |
| Bresser 5-in-1 | [Guide](Devices/Bresser5in1/readme.md), [Basic](Devices/Bresser5in1/Bresser5in1.yml) | 868 MHz |
| Bresser 5-in-1, 6-in-1 and 7-in-1 combined | [Guide](Devices/BresserMulti/readme.md), [WiFi](Devices/BresserMulti/BresserMulti.yml), [without WiFi, JSON via USB](Devices/BresserMulti/BresserMulti_no_wifi.yml) | 868 MHz |
| Vevor 7-in-1 | [Guide](Devices/Vevor7in1/readme.md), [Basic](Devices/Vevor7in1/vevor7in1.yml), [with BME280](Devices/Vevor7in1/vevor7in1_BME280.yml), [with BME280 and dew point](Devices/Vevor7in1/vevor7in1_BME280_dewpoint.yml) | 868 MHz |
| Infactory Wireless Sensor | [Guide](Devices/Infactory_WirelessOutdoorSensor/readme.md), [Infactory](Devices/Infactory_WirelessOutdoorSensor/Infactory.yml) | 433 MHz |
| WS2902 / Fine Offset 7-in-1 | [Guide](Devices/AmbientWeather_WS2902/readme.md) | 868 MHz (EU), other versions see guide |
| Fine Offset WH1080 / WH3080 | [Guide](Devices/FineOffset_WH1080/readme.md) | 868 MHz (EU), other versions see guide |
| Ecowitt WS80 / WS90 | [Guide](Devices/Ecowitt_WS80_WS90/readme.md) | 868 MHz |
| Other Ecowitt sensors, several at once | [Guide](Devices/Ecowitt_Sensors/readme.md) | 868 MHz (EU), other versions see guide |
| Davis Vantage Pro2 / Pro2 Plus | [Guide](Devices/Davis_VantagePro2/readme.md) | 868 MHz (EU) |

### Step by step

1. Install the [ESPHome Device Builder](https://esphome.io/guides/getting_started_hassio/) or update it. The configurations need ESPHome 2026.9.0 or newer, Infactory needs 2026.11.0 or newer.
2. Add your WiFi credentials and an encryption key to the ESPHome secrets. The key encrypts the connection to Home Assistant and firmware updates over WiFi:

   ```yaml
   wifi_ssid: "your-wifi-name"
   wifi_password: "your-wifi-password"
   # 32 random bytes in Base64, e.g. from: openssl rand -base64 32
   weatherstation__encryption_key: "your-key"
   ```

   The **Vevor** configurations use the name `wetterstation__encryption_key` for the key instead.

3. Create a new device in the ESPHome Device Builder and replace its YAML with the configuration for your station. The decoders are downloaded from this repository automatically.

   **Bresser 6-in-1 and Vevor:** If the YAML contains `timezone`, change it to match where you live. It is set to `Europe/Berlin`, see this [list of time zones](https://en.wikipedia.org/wiki/List_of_tz_database_time_zones).

4. Connect the ESP32 via USB and flash it. Later updates work over WiFi.
5. Open the log and wait for the first values. Depending on the station, this can take a few minutes.
6. Add the device in Home Assistant under **Settings → Devices & services**. It is usually discovered automatically.

### Update an existing device

This is only needed if your ESP32 already runs an older version without encryption and you update it over WiFi. For Vevor, see the [Vevor guide](Devices/Vevor7in1/readme.md#update-from-a-version-with-ota_password).

1. Add `weatherstation__encryption_key` to your ESPHome secrets. Keep your old YAML and only change its `api:` block. If it contains `reboot_timeout`, keep that line:

   ```yaml
   api:
     encryption:
       key: !secret weatherstation__encryption_key
   ```

2. Install it with ESPHome 2026.9.0 or newer. The log then shows `Encryption: offered, plaintext accepted`. If Home Assistant asks for the encryption key, enter the key from your secrets.
3. Switch to the new YAML and install it. The log then shows `Encryption: required`.

If you flash via USB, you can install the new YAML directly.

### Good to know

- **Infactory:** The configuration only accepts sensors on channel 3. Set your sensor to channel 3 or change `x.channel != 3` in the YAML.
- **Vevor:** If a neighbour has the same station, enter the ID from the log as `station_id` in the YAML.

# Troubleshooting

| Problem | What to do |
|---------|------------|
| CC1101 is not detected | Check the wiring, especially 3V3, GND, CSN and MISO |
| No values | Check that module and antenna match the frequency. Move the receiver closer to the station for a test |
| Values are often missing | Improve the antenna or position. If the frequency offset is constantly far from 0, correct `frequency` in the YAML |
| ESP32 is not found via USB | Try another cable. Hold BOOT while plugging in the ESP32 |
| BME280 shows no values | Check SDA and SCL, then try the address `0x77` |

## Credits & Acknowledgements

This project builds upon the excellent work and contributions of other developers and open-source projects.

Special thanks to:

- **[RTL_433 - project](https://github.com/merbanan/rtl_433)** - without them, this project would not have been possible

Thank you to all developers and contributors who make their work available to the open-source community. Their contributions provide a valuable foundation for projects like this one.
