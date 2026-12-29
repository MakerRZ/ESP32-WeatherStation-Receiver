# Infactory Wireless Outdoor Sensor

Receives the Infactory outdoor sensor (sold in Germany by
[Pearl](https://www.pearl.de/a-NC3982-3041.shtml)) with an ESP32-C3 and a CC1101
and sends the values to Home Assistant via WiFi. The sensor uses the Nexus
protocol, which ESPHome decodes itself. No additional decoder is needed.

**Sensors:** temperature, humidity, channel, sensor ID, battery

## Usage

1. Wire the CC1101 as shown in the [main readme](../../README.md#wiring).
   **Use a module and antenna for 433 MHz**, not 868 MHz.
2. Create a new device in the ESPHome Device Builder (2026.11.0 or newer) and
   replace its YAML with [`Infactory.yml`](Infactory.yml).
3. Make sure `wifi_ssid`, `wifi_password` and
   `weatherstation__encryption_key` are set in your ESPHome secrets, see
   [main readme](../../README.md#step-by-step). If your ESP32 already runs an
   older version, see
   [Update an existing device](../../README.md#update-an-existing-device) first.
4. Set the channel, see below.
5. Flash the ESP32-C3 and wait for the first values.

## Set the channel

The configuration only accepts sensors on **channel 3**. Either set your sensor
to channel 3 or change the number in this line of the YAML:

```cpp
if (x.channel != 3) return;
```

If you do not know the channel, add `dump: nexus` below `remote_receiver:`. The
log then shows every Nexus sensor in range:

```text
Received Nexus: address=0x85, channel=3, temperature=13.8, humidity=69, ...
```

## Several sensors on the same channel

If a neighbour uses the same channel, the values mix. Read the `address` of your
sensor in the log and add this line below the channel line, with your own address:

```cpp
if (x.address != 0x85) return;
```

The address may change after a battery change.

## Troubleshooting

| Problem | What to do |
|---------|------------|
| No values | Add `dump: nexus` and check whether the sensor appears with another channel |
| Nothing in the log with `dump: nexus` | Check wiring, module and antenna (433 MHz) |
| `on_nexus` is reported as invalid | Update ESPHome to 2026.11.0 or newer |

New values are shown at most every 30 seconds.
