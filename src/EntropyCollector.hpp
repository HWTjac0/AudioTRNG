#pragma once

#include <cmath>
#include <cstdint>
#include <mutex>
#include <vector>

class EntropyCollector {
  std::vector<uint8_t> _pool;
  mutable std::mutex _mutex;

  uint8_t _octet = 0;
  uint16_t _currentSample = 0;
  uint8_t _bitCounter = 0;
  int16_t _threshold = 0;
  uint32_t _holdCounter = 0;
  const uint32_t _holdTime = 480; // Ok. 10ms przy 48kHz

public:
  template <typename T>
  void feed(const T *samples, uint32_t count, uint8_t bitsToExtract) {
    std::lock_guard<std::mutex> lock(_mutex);
    for (uint32_t i = 0; i < count; i++) {
      int16_t sample = static_cast<int16_t>(samples[i]);

      if (std::abs(sample) >= _threshold) {
        _holdCounter = _holdTime;
      }

      if (_holdCounter == 0)
        continue;

      _holdCounter--;
      _currentSample = static_cast<uint16_t>(sample);

      // Extract specified number of least significant bits (LSB)
      for (short b = bitsToExtract - 1; b >= 0; b--) {
        uint8_t bit = (_currentSample >> b) & 1;
        _octet = (_octet << 1) | bit;
        _bitCounter++;

        if (_bitCounter == 8) {
          _pool.push_back(_octet);
          _octet = 0;
          _bitCounter = 0;
        }
      }
    }
  }

  std::vector<uint8_t> extract();
  size_t available() const;

  void setThreshold(int16_t threshold) { _threshold = threshold; }
};
