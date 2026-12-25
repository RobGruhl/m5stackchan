#pragma once
#include "Config.h"
#include "Behavior.h"

#if DUET_ENABLE_RADIO
#include <cstring>
#include <WiFi.h>
#include <esp_err.h>
#include <esp_idf_version.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace radio {
static QueueHandle_t inbox = nullptr;
static bool ready = false;
static const uint8_t broadcast[6] = {255, 255, 255, 255, 255, 255};
static duet::Cooldown tx, rx;

// This callback runs on the Wi-Fi task. Validate and post one byte without waiting.
// A full inbox drops the duplicate. No display, motor, reply, or serial calls here.
#if ESP_IDF_VERSION_MAJOR >= 5
inline void receive(const esp_now_recv_info_t*, const uint8_t* data, int len) {
#else
inline void receive(const uint8_t*, const uint8_t* data, int len) {
#endif
  if (duet::validHello(data, len, PAIR_TAG, ROBOT_ID)) {
    const uint8_t event = 1;
    xQueueSend(inbox, &event, 0);
  }
}

// Used only during setup, before a successful callback registration.
inline bool failed(const char* stage, esp_err_t error, bool espNowStarted = false) {
  Serial.printf("Radio unavailable at %s (%s)\n", stage, esp_err_to_name(error));
  if (espNowStarted) esp_now_deinit();
  if (inbox) {
    vQueueDelete(inbox);
    inbox = nullptr;
  }
  WiFi.mode(WIFI_OFF);
  return false;
}

inline bool begin() {
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA)) return failed("station mode", ESP_FAIL);
  // No WiFi.begin(), credentials or router. Do not wait forever at boot.
#if ESP_IDF_VERSION_MAJOR >= 5
  const uint32_t start = millis();
  while (!WiFi.STA.started()) {
    if (duet::elapsed(millis(), start) >= 1500) return failed("station start", ESP_ERR_TIMEOUT);
    delay(5);
  }
#endif
  if (!WiFi.setSleep(false)) return failed("power save", ESP_FAIL);
  esp_err_t error = esp_wifi_set_channel(RADIO_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (error != ESP_OK) return failed("channel", error);
  inbox = xQueueCreate(1, sizeof(uint8_t));
  if (!inbox) return failed("inbox", ESP_ERR_NO_MEM);

  error = esp_now_init();
  if (error != ESP_OK) return failed("ESP-NOW init", error);
  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, broadcast, sizeof(broadcast));
  peer.channel = RADIO_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  error = esp_now_add_peer(&peer);
  if (error != ESP_OK) return failed("broadcast peer", error, true);
  error = esp_now_register_recv_cb(receive);
  if (error != ESP_OK) return failed("receive callback", error, true);
  ready = true;
  return true;
}

inline void hello(uint32_t now) {
  if (!ready || !tx.allow(now)) return;
  uint8_t bytes[duet::helloSize];
  duet::encodeHello(bytes, PAIR_TAG, ROBOT_ID);
  const esp_err_t error = esp_now_send(broadcast, bytes, sizeof(bytes));
  Serial.printf("HELLO send enqueue: %s\n", error == ESP_OK ? "OK" : esp_err_to_name(error));
}

inline bool poll(uint32_t now) {
  uint8_t event;
  return ready && xQueueReceive(inbox, &event, 0) == pdTRUE && rx.allow(now);
}
}  // namespace radio

#else
namespace radio {
inline bool begin() { return false; }
inline void hello(uint32_t) {}
inline bool poll(uint32_t) { return false; }
}  // namespace radio
#endif
