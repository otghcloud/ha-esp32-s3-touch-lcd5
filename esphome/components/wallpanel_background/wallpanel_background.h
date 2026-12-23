#pragma once

#include "esphome/components/image/image.h"

namespace esphome::wallpanel_background {

class IndexedBackground : public image::Image {
 public:
  IndexedBackground(const uint8_t *data, int width, int height)
      : Image(data + 1024, width, height, image::IMAGE_TYPE_GRAYSCALE, image::TRANSPARENCY_OPAQUE),
        indexed_data_(data) {}

  lv_image_dsc_t *get_lv_image_dsc() override {
    auto *descriptor = Image::get_lv_image_dsc();
    // I8 stores a 256-entry opaque BGRA palette before the grayscale pixel indices.
    descriptor->header.cf = LV_COLOR_FORMAT_I8;
    descriptor->data = indexed_data_;
    descriptor->data_size = 1024 + this->width_ * this->height_;
    return descriptor;
  }

 private:
  const uint8_t *indexed_data_;
};

}  // namespace esphome::wallpanel_background
