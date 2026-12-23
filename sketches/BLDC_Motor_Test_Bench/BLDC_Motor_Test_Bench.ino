#include <ESPAsyncWebServer.h>  // install the right library by user "ESP32Async"! Link is the following:
                                // https://github.com/ESP32Async/ESPAsyncWebServer
#include <WiFi.h>

#include "Secrets.h"

// MACRO-DEFINED CONSTANTS

#define IGNORE_WIFI_EVENTS false
#define WEB_SERVER_PORT 80
#define MAX_RETRIES 5

// INSTANTIATING

AsyncWebServer server(WEB_SERVER_PORT);

// TEST BENCH

void getNetworkInfo() {
  // comes from the sketch CLEAN_WEB_SERVER_Demo

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("[*] Network information for "));
    Serial.println(SECRET_SSID);

    Serial.println("[+] BSSID : " + WiFi.BSSIDstr());
    Serial.print(F("[+] Gateway IP : "));
    Serial.println(WiFi.gatewayIP().toString());
    Serial.print(F("[+] Subnet Mask : "));
    Serial.println(WiFi.subnetMask().toString());
    Serial.println((String) "[+] RSSI : " + WiFi.RSSI() + " dB");
    Serial.print(F("[+] ESP32 IP : "));
    Serial.println(WiFi.localIP().toString());
  }
}

void WiFiEventHandler(WiFiEvent_t event) {
  // comes from the sketch CLEAN_WEB_SERVER_Demo

  Serial.printf("Got Event: %d\n", event);
}

void initWiFi() {
  // comes from the sketch CLEAN_WEB_SERVER_Demo

  esp_log_level_set("wifi", ESP_LOG_NONE);

  uint8_t retryCount = 0;

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  // Don't save the WiFi settings to flash memory (NVS)

  Serial.println(F("*********************************************************"));

  if (!IGNORE_WIFI_EVENTS)
    WiFi.onEvent(WiFiEventHandler);

  while (WiFi.status() != WL_CONNECTED && retryCount < MAX_RETRIES) {
    retryCount++;
    Serial.printf("[+] Connecting to %s (Attempt %d/%d)...", SECRET_SSID, retryCount, MAX_RETRIES);

    WiFi.disconnect(true);
    delay(100);

    WiFi.begin(SECRET_SSID, SECRET_WPA_PASS);

    uint8_t timeoutCounter = 0;
    while (WiFi.status() != WL_CONNECTED && timeoutCounter < 20) {
      delay(250);
      Serial.print(".");
      timeoutCounter++;
    }
    Serial.println("");

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println(F("[-] Association failed or timed out. Backing off..."));
      delay(retryCount * 2000);
    }
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("[-] CRITICAL: WiFi connection failed completely. Sleeping..."));
    while (true)
      delay(500);
  }

  Serial.println(F("[+] Successfully connected to the WiFi network!"));
  Serial.println(F("*********************************************************"));

  getNetworkInfo();
}

void initWebServer() {
  server.begin();
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "Hello World");
  });
}

void setup() {
  Serial.begin(115200);

  initWiFi();
  initWebServer();
}

void loop() {

}
