#pragma once
// A live view on the robot's own screen. Frames stay in memory and are never saved or sent.
#include <algorithm>
#include <esp_camera.h>

namespace duet {
namespace mirror {

// Swap left and right like a real mirror. Robot 1's camera showed the same picture
// with its own mirror setting on or off, so each row is reversed here instead.
constexpr bool flipLeftRight = true;
constexpr uint32_t frameTimeout = 3000;

bool running = false;
uint32_t lastFrameAt = 0;
uint32_t framesShown = 0;

inline void stop() {
  if (!running) return;
  running = false;
  esp_camera_deinit();
}

// Takes a moment. The camera is only powered up by a local tap.
inline bool start(uint32_t now) {
  if (running) return true;
  camera_config_t c = {};
  c.pin_pwdn = c.pin_reset = c.pin_xclk = -1;
  // Borrow the open internal I2C bus. Touch, lights and power also live on it.
  c.pin_sccb_sda = c.pin_sccb_scl = -1;
  c.sccb_i2c_port = M5.In_I2C.getPort();
  // CoreS3 wiring from M5Stack's M5CoreS3 library.
  c.pin_d0 = 39; c.pin_d1 = 40; c.pin_d2 = 41; c.pin_d3 = 42;
  c.pin_d4 = 15; c.pin_d5 = 16; c.pin_d6 = 48; c.pin_d7 = 47;
  c.pin_vsync = 46; c.pin_href = 38; c.pin_pclk = 45;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_RGB565;
  c.frame_size = FRAMESIZE_QVGA;  // 320x240, the same as the screen
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;  // The driver cleans up after a failure.
  running = true;
  lastFrameAt = now;
  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor) {
    sensor->set_hmirror(sensor, 0);
    sensor->set_vflip(sensor, 0);
  }
  return true;
}

// Copy a waiting frame. Never wait for one, so STOP stays responsive.
inline bool draw(M5Canvas& canvas, uint32_t now) {
  if (!running || !esp_camera_available_frames()) return false;
  camera_fb_t* frame = esp_camera_fb_get();
  if (!frame) return false;
  const bool ok = frame->width == size_t(screenWidth) && frame->height == size_t(screenHeight) &&
                  frame->len == size_t(screenWidth) * screenHeight * 2;
  if (ok) {
    uint16_t* pixels = reinterpret_cast<uint16_t*>(frame->buf);
    for (int y = 0; flipLeftRight && y < screenHeight; ++y) {
      std::reverse(pixels + y * screenWidth, pixels + (y + 1) * screenWidth);
    }
    canvas.pushImage(0, 0, screenWidth, screenHeight, pixels);
    lastFrameAt = now;
    ++framesShown;
  }
  esp_camera_fb_return(frame);
  return ok;
}

// Make one unflipped JPEG, so writing reads normally. The caller must free() it.
inline bool snapshot(uint8_t** jpeg, size_t* size) {
  if (!running || !esp_camera_available_frames()) return false;
  camera_fb_t* frame = esp_camera_fb_get();
  if (!frame) return false;
  const bool ok = frame2jpg(frame, 80, jpeg, size);
  esp_camera_fb_return(frame);
  return ok;
}

inline bool stalled(uint32_t now) {
  return running && elapsed(now, lastFrameAt) >= frameTimeout;
}

}  // namespace mirror
}  // namespace duet
