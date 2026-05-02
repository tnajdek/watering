// ESP32C3 board

#include <SuplaDevice.h>
#include <supla/sensor/impulse_counter.h>
#include <supla/control/relay.h>
// Remove below line if you don't want to have internal LED blinking on each impulse
#include <supla/control/internal_pin_output.h>
#include <supla/events.h>
#include <supla/control/rgb_leds.h>

// Choose where Supla should store counter data in persistant memory
// We recommend to use external FRAM memory 
#define STORAGE_OFFSET 100
#include <supla/storage/eeprom.h>
Supla::Eeprom eeprom(STORAGE_OFFSET);
// #include <supla/storage/fram_spi.h>
// Supla::FramSpi fram(STORAGE_OFFSET);

// Choose proper network interface for your card:
#ifdef ARDUINO_ARCH_AVR
  // Arduino Mega with EthernetShield W5100:
  #include <supla/network/ethernet_shield.h>
  // Ethernet MAC address
  uint8_t mac[6] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05};
  Supla::EthernetShield ethernet(mac);

  // Arduino Mega with ENC28J60:
  // #include <supla/network/ENC28J60.h>
  // Supla::ENC28J60 ethernet(mac);
#elif defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32)
  // ESP8266 and ESP32 based board:
  #include <supla/network/esp_wifi.h>
  Supla::ESPWifi wifi("YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD");
#endif

#define RED_PIN              3
#define GREEN_PIN            4
#define BLUE_PIN             5

void setup() {

  Serial.begin(115200);

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  RGB_color(255, 0, 0);

  // Replace the falowing GUID with value that you can retrieve from https://www.supla.org/arduino/get-guid
  char GUID[SUPLA_GUID_SIZE] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};

  // Replace the following AUTHKEY with value that you can retrieve from: https://www.supla.org/arduino/get-authkey
  char AUTHKEY[SUPLA_AUTHKEY_SIZE] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};

  /*
   * Having your device already registered at cloud.supla.org,
   * you want to change CHANNEL sequence or remove any of them,
   * then you must also remove the device itself from cloud.supla.org.
   * Otherwise you will get "Channel conflict!" error.
   */
  
  // CHANNEL1 - Impulse Counter on pin 10, counting falling edge (from HIGH to LOW), with pullup on pin, and 10 ms debounce timeout
  auto ic2 = new Supla::Sensor::ImpulseCounter(10, false, true, 10);
  auto relay1 = new Supla::Control::Relay(0);
  auto relay2 = new Supla::Control::Relay(8);
  auto relay3 = new Supla::Control::Relay(7);
  auto relay4 = new Supla::Control::Relay(6);
  auto relay5 = new Supla::Control::Relay(1);
  auto relay6 = new Supla::Control::Relay(2);

  

  auto led1 = new Supla::Control::InternalPinOutput(19);
  led1->setDurationMs(100);
  ic2->addAction(Supla::TURN_ON, led1, Supla::ON_CHANGE);


  /*
   * Server address is available at https://cloud.supla.org 
   * If you do not have an account, you can create it at https://cloud.supla.org/account/create
   * SUPLA and SUPLA CLOUD are free of charge
   */

  SuplaDevice.begin(GUID,              // Global Unique Identifier 
                    "svr56.supla.org",  // SUPLA server address
                    "your-email@example.com",   // Email address used to login to Supla Cloud
                    AUTHKEY);          // Authorization key
    
}

void loop() {
  SuplaDevice.iterate();
  if(wifi.connected()) {
    RGB_color(0, 255, 0);
  } else {
    RGB_color(255, 255, 0);
  }
}

void RGB_color(int red_light_value, int green_light_value, int blue_light_value)
 {
  analogWrite(RED_PIN, red_light_value);
  analogWrite(GREEN_PIN, green_light_value);
  analogWrite(BLUE_PIN, blue_light_value);
}
