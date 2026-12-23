#pragma once

#include <algorithm>
#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#ifdef USE_ESP32
#include <esp_heap_caps.h>
#endif

namespace wallpanel {

class RedrawDiagnostics {
 public:
  class RenderScope {
   public:
    RenderScope(int view, size_t page)
        : enabled_(instance().component_ != nullptr), view_(view), page_(page),
          start_(enabled_ ? esphome::micros() : 0) {}
    ~RenderScope() {
      if (enabled_)
        ESP_LOGI("redraw_debug", "Model view=%d page=%u prepare_us=%u",
                 view_, unsigned(page_), unsigned(esphome::micros() - start_));
    }

   private:
    bool enabled_;
    int view_;
    size_t page_;
    uint32_t start_;
  };

  static RedrawDiagnostics &instance() {
    static RedrawDiagnostics diagnostics;
    return diagnostics;
  }

  void attach(esphome::lvgl::LvglComponent *component) {
    if (component_ != nullptr) return;
    component_ = component;
    lv_display_add_event_cb(component->get_disp(), [](lv_event_t *event) {
      static_cast<RedrawDiagnostics *>(lv_event_get_user_data(event))->on_event(event);
    }, LV_EVENT_ALL, this);
    ESP_LOGI("redraw_debug", "Diagnostics enabled; durations are microseconds; render includes nested flushes");
    report_memory();
  }

  void report_memory() const {
#ifdef USE_ESP32
    ESP_LOGI("redraw_debug", "Memory internal_free=%u internal_largest=%u psram_free=%u psram_largest=%u",
             unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
             unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
             unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)),
             unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
#endif
  }

 private:
  void on_event(lv_event_t *event) {
    const uint32_t now = esphome::micros();
    switch (lv_event_get_code(event)) {
      case LV_EVENT_REFR_START:
        refresh_start_ = now;
        render_us_ = flush_us_ = wait_us_ = pixels_ = flushes_ = 0;
        break;
      case LV_EVENT_RENDER_START:
        render_start_ = now;
        break;
      case LV_EVENT_RENDER_READY:
        render_us_ += uint32_t(now - render_start_);
        break;
      case LV_EVENT_FLUSH_START: {
        flush_start_ = now;
        const auto *area = static_cast<const lv_area_t *>(lv_event_get_param(event));
        pixels_ += (area->x2 - area->x1 + 1) * (area->y2 - area->y1 + 1);
        if (flushes_ == 0) bounds_ = *area;
        else {
          bounds_.x1 = std::min(bounds_.x1, area->x1);
          bounds_.y1 = std::min(bounds_.y1, area->y1);
          bounds_.x2 = std::max(bounds_.x2, area->x2);
          bounds_.y2 = std::max(bounds_.y2, area->y2);
        }
        flushes_++;
        break;
      }
      case LV_EVENT_FLUSH_FINISH:
        flush_us_ += uint32_t(now - flush_start_);
        break;
      case LV_EVENT_FLUSH_WAIT_START:
        wait_start_ = now;
        break;
      case LV_EVENT_FLUSH_WAIT_FINISH:
        wait_us_ += uint32_t(now - wait_start_);
        break;
      case LV_EVENT_REFR_READY:
        if (flushes_ != 0)
          ESP_LOGI("redraw_debug",
                   "Refresh rotation=%d size=%dx%d total_us=%u render_us=%u flush_us=%u wait_us=%u "
                   "flushes=%u pixels=%u bounds=(%d,%d)-(%d,%d)",
                   int(component_->get_rotation()), component_->get_width(), component_->get_height(),
                   unsigned(now - refresh_start_), unsigned(render_us_), unsigned(flush_us_), unsigned(wait_us_),
                   unsigned(flushes_), unsigned(pixels_), int(bounds_.x1), int(bounds_.y1),
                   int(bounds_.x2), int(bounds_.y2));
        break;
      default:
        break;
    }
  }

  esphome::lvgl::LvglComponent *component_{nullptr};
  uint32_t refresh_start_{0}, render_start_{0}, flush_start_{0}, wait_start_{0};
  uint32_t render_us_{0}, flush_us_{0}, wait_us_{0}, pixels_{0}, flushes_{0};
  lv_area_t bounds_{};
};

}  // namespace wallpanel
