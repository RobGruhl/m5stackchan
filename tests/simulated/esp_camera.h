#pragma once
// Desktop-only stand-in for the slice of Espressif's camera driver used by Mirror.h.
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

typedef int esp_err_t;
constexpr esp_err_t ESP_OK = 0;
enum { LEDC_TIMER_0, LEDC_CHANNEL_0 = 0, PIXFORMAT_RGB565 = 0, FRAMESIZE_QVGA = 0,
       CAMERA_FB_IN_PSRAM = 0, CAMERA_GRAB_LATEST = 1 };

struct camera_config_t {
  int pin_pwdn, pin_reset, pin_xclk, pin_sccb_sda, pin_sccb_scl;
  int pin_d7, pin_d6, pin_d5, pin_d4, pin_d3, pin_d2, pin_d1, pin_d0;
  int pin_vsync, pin_href, pin_pclk, xclk_freq_hz, ledc_timer, ledc_channel;
  int pixel_format, frame_size, jpeg_quality;
  size_t fb_count;
  int fb_location, grab_mode, sccb_i2c_port;
};
struct camera_fb_t { uint8_t* buf; size_t len, width, height; };
struct sensor_t {
  int (*set_hmirror)(sensor_t*, int);
  int (*set_vflip)(sensor_t*, int);
};

struct FakeCamera {
  bool on = false, works = true, frameReady = false;
  int starts = 0, held = 0;
} camera;

inline int fakeFlip(sensor_t*, int) { return 0; }
inline esp_err_t esp_camera_init(const camera_config_t* c) {
  // Opening a second bus on these pins would cut off touch, lights and power.
  assert(!camera.on && c->pin_sccb_sda == -1 && c->sccb_i2c_port == 1);
  ++camera.starts;
  camera.on = camera.works;
  return camera.works ? ESP_OK : -1;
}
inline esp_err_t esp_camera_deinit() {
  assert(camera.on && camera.held == 0);
  camera.on = false;
  return ESP_OK;
}
inline sensor_t* esp_camera_sensor_get() {
  static sensor_t sensor = {fakeFlip, fakeFlip};
  return &sensor;
}
inline bool esp_camera_available_frames() { return camera.frameReady; }
inline camera_fb_t* esp_camera_fb_get() {
  assert(camera.on && camera.frameReady);  // Otherwise the real call could block.
  static uint16_t pixels[320 * 240];
  static camera_fb_t frame = {reinterpret_cast<uint8_t*>(pixels), sizeof(pixels), 320, 240};
  for (int i = 0; i < 320 * 240; ++i) pixels[i] = uint16_t(i);  // Every pixel knows its place.
  ++camera.held;
  return &frame;
}
inline void esp_camera_fb_return(camera_fb_t*) { --camera.held; }
inline bool frame2jpg(camera_fb_t* frame, uint8_t, uint8_t** out, size_t* size) {
  // The snapshot must be taken before the mirror flips a frame.
  const uint16_t* pixels = reinterpret_cast<const uint16_t*>(frame->buf);
  assert(pixels[0] == 0 && pixels[1] == 1);
  *size = 1000;
  *out = static_cast<uint8_t*>(std::calloc(1, *size));
  return true;
}
