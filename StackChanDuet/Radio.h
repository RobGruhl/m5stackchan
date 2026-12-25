#pragma once
#include <cstring>
#include "Config.h"
#include "Behavior.h"
#if DUET_ENABLE_RADIO
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
namespace radio {
static QueueHandle_t inbox=nullptr;
static bool ready=false;
static uint8_t broadcast[6]={255,255,255,255,255,255};
static duet::Cooldown tx,rx;
// Callback runs on Wi-Fi task. Only validate and enqueue a one-byte event.
#if ESP_IDF_VERSION_MAJOR >= 5
inline void receive(const esp_now_recv_info_t*,const uint8_t* data,int len){
#else
inline void receive(const uint8_t*,const uint8_t* data,int len){
#endif
  if(duet::validHello(data,len,PAIR_TAG,ROBOT_ID)){uint8_t event=1;xQueueSend(inbox,&event,0);}
}
inline bool begin(){
  inbox=xQueueCreate(1,sizeof(uint8_t)); if(!inbox)return false;
  WiFi.mode(WIFI_STA); WiFi.disconnect(); WiFi.setSleep(false);
  if(esp_wifi_set_channel(RADIO_CHANNEL,WIFI_SECOND_CHAN_NONE)!=ESP_OK)return false;
  if(esp_now_init()!=ESP_OK)return false;
  esp_now_peer_info_t peer{}; memcpy(peer.peer_addr,broadcast,6);
  peer.channel=RADIO_CHANNEL;peer.ifidx=WIFI_IF_STA;peer.encrypt=false;
  if(esp_now_add_peer(&peer)!=ESP_OK || esp_now_register_recv_cb(receive)!=ESP_OK){esp_now_deinit();return false;}
  ready=true;return true;
}
inline void hello(uint32_t now){
  if(!ready||!tx.allow(now))return;
  uint8_t bytes[8];duet::encodeHello(bytes,PAIR_TAG,ROBOT_ID);
  Serial.printf("HELLO send enqueue: %s\n",esp_now_send(broadcast,bytes,sizeof(bytes))==ESP_OK?"OK":"failed");
}
inline bool poll(uint32_t now){uint8_t e;return ready&&xQueueReceive(inbox,&e,0)==pdTRUE&&rx.allow(now);}
}
#else
namespace radio {inline bool begin(){return false;}inline void hello(uint32_t){}inline bool poll(uint32_t){return false;}}
#endif
