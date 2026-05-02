# Watering system

ESP32-C3 watering controller running [SuplaDevice](https://github.com/SUPLA/supla-device): six relays (irrigation valves), one impulse counter (water meter), exposed to the Supla cloud.

## Build & flash

Open `watering.ino` in Arduino IDE and select **Tools -> Board -> esp32 -> ESP32C3 Dev Module**. Then under **Tools**:

- **Partition Scheme**: `Minimal SPIFFS (1.9MB APP with OTA / 128KB SPIFFS)` -- the default 1.2 MB app partition is too small for SuplaDevice + LittleFS.
- **USB CDC On Boot**: `Disabled` -- the Waveshare ESP-C3-32S-Kit flashes via the onboard CH340 UART (GPIO 20/21), not the native USB-CDC peripheral.

Install the **SuplaDevice** library (and its transitive deps **DallasTemperature** + **OneWire**) via Library Manager.

## First-time setup

1. Power up. The device has no credentials, so it boots into **Config Mode** and advertises an open Wi-Fi AP `WATERING-XXXXXX` (the suffix is the last three bytes of the MAC).
2. Connect a phone to that AP, open `http://192.168.4.1` (Use Suppla App -- it does that automatically)
3. Fill in your home Wi-Fi (SSID + password), Supla server, and Supla account email. Save.
4. The device reboots, connects, generates its own GUID + AuthKey, and registers with the Supla cloud.

The **Supla mobile app**'s "Add device -> I/O device with Wi-Fi" walks the user through the same flow.

## GPIO 9 button

| Gesture | Action |
|----|----|
| Hold ~5 s in normal mode | Enter Config Mode (change Wi-Fi, server, etc.) |
| Hold ~5 s again while in Config Mode | Factory reset -- wipes saved config and GUID; next boot starts over |
| Single click while in Config Mode | Save changes and leave Config Mode (reboots) |

Config Mode can also be triggered remotely from the Supla mobile app ("Enter configuration mode").

## LED feedback

Two LEDs report state -- the GPIO 19 single LED follows the SuplaDevice library's standard blink sequences, the RGB LED on GPIO 3/4/5 maps state to color.

| RGB color | GPIO 19 LED | Meaning |
|----|----|----|
| Blue, slow pulse | 100/100 ms blink | Config Mode -- waiting for user |
| Yellow | 2 s blink | Joining Wi-Fi |
| Cyan | 500 ms blink | Connecting to Supla server |
| Green | Solid on | Operational |
| White flash | -- | Saving config, about to reboot |
| Magenta | 20/20 ms blink | OTA software update in progress |
| Red | 300/100 ms blink | Fault -- check the serial log at 115200 baud |

## Connector strip

External terminal block on the device, listed from the **USB side** (bottom) to the **antenna side** (top):

```
                          antenna (top)
                      +---------------+
                 11   |   5V DC -     |   flow meter ground
                 10   |   IO          |   flow meter signal       (GPIO 10)
                  9   |   5V DC +     |   flow meter power
                      +---------------+
                  8   |   IO          |   relay output
                  7   |   IO          |   relay output
                  6   |   IO          |   relay output
                  5   |   IO          |   relay output
           ====>  4   |   IO          |   relay output            (GPIO 8) <====
                  3   |   IO          |   relay output
                      +---------------+
                  2   |   5V DC -     |   board power ground
                  1   |   5V DC +     |   board power 5 V
                      +---------------+
                            USB
                      +---------------+
                      | (RESET) (BOOT)|
                      +---------------+
                         ^       ^
                         |       +-- GPIO 9 -- HOLD 5 s for Supla config mode
                         +---------- hard reset (reboots chip, no firmware role)
                          bottom of the device
```

**Terminal #4 is wired to GPIO 8.** GPIO 8 is an ESP32-C3 strapping pin -- if it is held LOW at reset, the chip enters USB-Serial-JTAG download mode (`boot:0x0 (USB_BOOT)`) instead of UART download mode, and the onboard CH340 cannot flash it. **Disconnect terminal #4 before every firmware upload**, then plug it back once flashing succeeds. None of the other terminals need to be touched.

## Firmware GPIO map

| GPIO | Use |
|----|----|
| 0, 1, 2, 6, 7, 8 | Relays 1-6 |
| 3, 4, 5 | RGB status LED (R, G, B) |
| 9 | Config / factory-reset button (idle HIGH, button to GND) |
| 10 | Impulse counter input (water meter, falling edge, internal pull-up) |
| 19 | Status LED |
