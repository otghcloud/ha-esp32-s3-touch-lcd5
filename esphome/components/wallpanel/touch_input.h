#pragma once

#include <algorithm>
#include <vector>
#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/core/log.h"

namespace wallpanel {

class ReleasedTouchInput {
 public:
  static void attach(lv_display_t *display) {
    for (auto *input = lv_indev_get_next(nullptr); input != nullptr; input = lv_indev_get_next(input)) {
      if (lv_indev_get_type(input) != LV_INDEV_TYPE_POINTER || lv_indev_get_display(input) != display)
        continue;
      auto &callbacks = instance().callbacks_;
      if (std::any_of(callbacks.begin(), callbacks.end(), [input](const auto &entry) { return entry.input == input; }))
        continue;
      auto original = lv_indev_get_read_cb(input);
      if (original == nullptr) {
        ESP_LOGE("dashboard", "Cannot attach released touch correction: no input callback");
        continue;
      }
      callbacks.push_back({input, original});
      lv_indev_set_read_cb(input, [](lv_indev_t *device, lv_indev_data_t *data) {
        for (const auto &entry : instance().callbacks_) {
          if (entry.input != device) continue;
          entry.original(device, data);
          if (data->state == LV_INDEV_STATE_RELEASED) {
            auto *display = lv_indev_get_display(device);
            const int width = lv_display_get_horizontal_resolution(display);
            const int height = lv_display_get_vertical_resolution(display);
            if (data->point.x < 0 || data->point.x >= width || data->point.y < 0 || data->point.y >= height) {
              ESP_LOGD("dashboard", "Correcting stale released touch (%d,%d) for %dx%d",
                       int(data->point.x), int(data->point.y), width, height);
              data->point.x = std::clamp<int32_t>(data->point.x, 0, width - 1);
              data->point.y = std::clamp<int32_t>(data->point.y, 0, height - 1);
            }
          }
          return;
        }
        ESP_LOGE("dashboard", "Missing original touch input callback");
      });
    }
  }

 private:
  struct Callback {
    lv_indev_t *input;
    lv_indev_read_cb_t original;
  };
  static ReleasedTouchInput &instance() {
    static ReleasedTouchInput input;
    return input;
  }
  std::vector<Callback> callbacks_;
};

}  // namespace wallpanel
