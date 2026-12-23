#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wallpanel {

inline void blit_portrait_565(uint16_t *destination, int width, const uint16_t *source,
                              int x, int y, int w, int h, size_t stride) {
  constexpr int TILE = 16;
  uint16_t tile[TILE][TILE];
  for (int sy = 0; sy < h; sy += TILE) {
    const int rows = std::min(TILE, h - sy);
    for (int sx = 0; sx < w; sx += TILE) {
      const int columns = std::min(TILE, w - sx);
      // Both PSRAM reads and writes stay contiguous; transpose in internal stack memory.
      for (int row = 0; row < rows; row++) {
        const uint16_t *input = source + size_t(sy + row) * stride + sx;
        for (int column = 0; column < columns; column++)
          tile[column][rows - row - 1] = input[column];
      }
      for (int column = 0; column < columns; column++)
        memcpy(destination + size_t(x + sx + column) * width + width - y - sy - rows,
               tile[column], size_t(rows) * sizeof(uint16_t));
    }
  }
}

}  // namespace wallpanel
