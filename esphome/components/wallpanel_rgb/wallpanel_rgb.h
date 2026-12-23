#pragma once

#include "esphome/components/mipi_rgb/mipi_rgb.h"
#include "esphome/components/wallpanel/rotation.h"

namespace esphome::wallpanel_rgb {

class WallpanelRgb : public mipi_rgb::MipiRgb {
 public:
  using MipiRgb::MipiRgb;
  // ESP-IDF detects incomplete bounce transfers and recovers at VSYNC.
  // Unconditional restarts can themselves shift a frame when the ISR runs late.
  void loop() override {}
  void dump_config() override {
    MipiRgb::dump_config();
    ESP_LOGCONFIG("wallpanel_rgb", "Portrait copy: tiled 16x16 RGB565");
    ESP_LOGCONFIG("wallpanel_rgb", "RGB recovery: automatic on incomplete bounce transfers");
#ifdef USE_ESP32_VARIANT_ESP32S3
    ESP_LOGCONFIG("wallpanel_rgb", "Cache: instruction=%u KiB data=%u KiB data-line=%u bytes",
                  unsigned(CONFIG_ESP32S3_INSTRUCTION_CACHE_SIZE / 1024),
                  unsigned(CONFIG_ESP32S3_DATA_CACHE_SIZE / 1024),
                  unsigned(CONFIG_ESP32S3_DATA_CACHE_LINE_SIZE));
#endif
  }

 protected:
  void draw_pixels_internal(int x, int y, int w, int h, const uint8_t *ptr,
                            display::ColorBitness bitness, bool big_endian,
                            int x_offset, int y_offset, int x_pad) override {
    if (this->rotation_ != display::DISPLAY_ROTATION_90_DEGREES || this->buffer_ != nullptr ||
        bitness != display::COLOR_BITNESS_565 || big_endian != this->big_endian_ || this->is_clipping()) {
      MipiRgb::draw_pixels_internal(x, y, w, h, ptr, bitness, big_endian, x_offset, y_offset, x_pad);
      return;
    }
    if (this->is_failed() || w <= 0 || h <= 0) return;
    if (x < 0 || y < 0 || x + w > this->get_width() || y + h > this->get_height()) {
      ESP_LOGE("wallpanel_rgb", "Invalid portrait flush (%d,%d) %dx%d", x, y, w, h);
      return;
    }
    const size_t stride = size_t(x_offset) + w + x_pad;
    const auto *source = reinterpret_cast<const uint16_t *>(ptr) + size_t(y_offset) * stride + x_offset;
    wallpanel::blit_portrait_565(this->fb_, this->width_, source, x, y, w, h, stride);
  }
};

}  // namespace esphome::wallpanel_rgb
