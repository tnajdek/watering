// ESP32C3 board

#include <SuplaDevice.h>
#include <supla/sensor/impulse_counter.h>
#include <supla/control/relay.h>
#include <supla/control/button.h>
#include <supla/device/status_led.h>
#include <supla/network/esp_wifi.h>
#include <supla/network/esp_web_server.h>
#include <supla/network/html/device_info.h>
#include <supla/network/html/wifi_parameters.h>
#include <supla/network/html/protocol_parameters.h>
#include <supla/storage/eeprom.h>
#include <supla/storage/littlefs_config.h>

// Storage offset chosen so it does not collide with LittleFS partition usage.
// Eeprom holds element state (impulse counter); LittleFsConfig holds Wi-Fi,
// Supla server, email, GUID and AuthKey -- written by the captive portal.
#define STORAGE_OFFSET 100
Supla::Eeprom eeprom(STORAGE_OFFSET);
Supla::LittleFsConfig configSupla;

Supla::ESPWifi wifi;
Supla::EspWebServer suplaServer;

Supla::Html::DeviceInfo htmlDeviceInfo(&SuplaDevice);
Supla::Html::WifiParameters htmlWifi;
Supla::Html::ProtocolParameters htmlProto;

#define RED_PIN              3
#define GREEN_PIN            4
#define BLUE_PIN             5
#define STATUS_LED_PIN       19
#define CFG_BUTTON_PIN       9

void setup() {
  Serial.begin(115200);

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  RGB_color(255, 0, 0);

  // Hostname / AP SSID base. generateHostname() uppercases this and appends
  // the last 3 bytes of the MAC, e.g. "WATERING-AABBCC".
  SuplaDevice.setName("Watering");

  // Single LED that mirrors device status with library-provided blink
  // sequences (config mode = 100/100 ms, connecting = 2 s, ready = solid,
  // error = 300/100 ms).
  new Supla::Device::StatusLed(STATUS_LED_PIN, false);

  // Channel order is part of the device's Supla identity -- preserve it.
  new Supla::Sensor::ImpulseCounter(10, false, true, 10);
  new Supla::Control::Relay(0);
  new Supla::Control::Relay(8);
  new Supla::Control::Relay(7);
  new Supla::Control::Relay(6);
  new Supla::Control::Relay(1);
  new Supla::Control::Relay(2);

  // GPIO 9 is the BOOT/strapping pin on most ESP32-C3 dev boards; idle HIGH
  // with internal pull-up, button shorts to GND. configureAsConfigButton()
  // wires the standard Supla gestures: 5 s hold in normal mode -> enter
  // config mode; 5 s hold while already in config mode -> factory reset;
  // single click while in config mode -> leave and reboot.
  auto cfgButton =
    new Supla::Control::Button(CFG_BUTTON_PIN, true, true);
  cfgButton->configureAsConfigButton(&SuplaDevice);

  // StartInCfgMode -> on factory-fresh flash the device immediately starts
  // its AP "WATERING-XXXXXX" with the web form at http://192.168.4.1.
  // GUID and AuthKey are generated on first run.
  SuplaDevice.setInitialMode(Supla::InitialMode::StartInCfgMode);
  SuplaDevice.begin();
}

void loop() {
  SuplaDevice.iterate();
  updateRgbStatus();
}

void updateRgbStatus() {
  switch (SuplaDevice.getCurrentStatus()) {
    case STATUS_CONFIG_MODE: {
      // Slow blue pulse so it is obvious the device is waiting for the user.
      int v = abs(int((millis() / 8) % 510) - 255);
      RGB_color(0, 0, v);
      break;
    }
    case STATUS_INITIALIZED:
    case STATUS_NETWORK_DISCONNECTED:
      RGB_color(255, 200, 0);  // yellow -- joining Wi-Fi
      break;
    case STATUS_REGISTER_IN_PROGRESS:
    case STATUS_SERVER_DISCONNECTED:
      RGB_color(0, 200, 255);  // cyan -- talking to Supla server
      break;
    case STATUS_REGISTERED_AND_READY:
      RGB_color(0, 255, 0);  // green -- operational
      break;
    case STATUS_SOFTWARE_RESET:
      RGB_color(255, 255, 255);  // white flash before reboot
      break;
    case STATUS_SW_DOWNLOAD:
      RGB_color(255, 0, 255);  // magenta -- OTA in progress
      break;
    default:
      RGB_color(255, 0, 0);  // red -- fault, see serial log
      break;
  }
}

void RGB_color(int red_light_value, int green_light_value, int blue_light_value) {
  analogWrite(RED_PIN, red_light_value);
  analogWrite(GREEN_PIN, green_light_value);
  analogWrite(BLUE_PIN, blue_light_value);
}
