#pragma once
#include <malloc.h>
#include "esphome/components/display/display_buffer.h"
#include "esphome/components/lvgl/lvgl_esphome.h"
#include "src/widgets/slider/lv_slider_private.h"
#include "esphome/components/wallpanel/rotation.h"
#include <vector>
class TestDisplay : public esphome::display::DisplayBuffer {
 public:
  void setup() override {
    lv_display_add_event_cb(lv_display_get_default(), [](lv_event_t *event) {
      auto *display = static_cast<TestDisplay *>(lv_event_get_user_data(event));
      display->startup_refresh_requests++;
    }, LV_EVENT_REFR_REQUEST, this);
  }
  float get_setup_priority() const override { return esphome::setup_priority::HARDWARE; }
  void update() override {}
  size_t startup_refresh_requests{0};
  int sample_x{5};
  int sample_y{400};
  esphome::Color sample_pixel;
  size_t allocated_bytes() const { return mallinfo2().uordblks; }
  bool portrait_blit_matches_reference() const {
    for (const auto &area : {lv_area_t{0, 0, 479, 799}, lv_area_t{13, 27, 31, 59},
                             lv_area_t{479, 799, 479, 799}, lv_area_t{0, 0, 14, 14},
                             lv_area_t{16, 16, 31, 31}, lv_area_t{7, 11, 23, 27}}) {
      const int w = area.x2 - area.x1 + 1, h = area.y2 - area.y1 + 1;
      const size_t stride = w + 8;
      std::vector<uint16_t> source(stride * (h + 2));
      for (size_t i = 0; i < source.size(); i++) source[i] = uint16_t(i * 73 + 19);
      std::vector<uint16_t> actual(800 * 480 + 32, 0xABCD), expected = actual;
      const auto *origin = source.data() + 2 * stride + 3;
      wallpanel::blit_portrait_565(actual.data() + 16, 800, origin, area.x1, area.y1, w, h, stride);
      for (int py = 0; py < h; py++)
        for (int px = 0; px < w; px++)
          expected[16 + (area.x1 + px) * 800 + 799 - area.y1 - py] = origin[py * stride + px];
      if (actual != expected) return false;
    }
    return true;
  }
  esphome::display::DisplayType get_display_type() override {
    return esphome::display::DISPLAY_TYPE_COLOR;
  }
 protected:
  int get_width_internal() override { return 800; }
  int get_height_internal() override { return 480; }
  void draw_absolute_pixel_internal(int x, int y, esphome::Color color) override {
    if (x == sample_x && y == sample_y)
      this->sample_pixel = color;
  }
};
