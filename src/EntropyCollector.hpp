#pragma once

#include <cstdint>
#include <mutex>
#include <vector>

class EntropyCollector
{
  std::vector<uint8_t> _pool;
  mutable std::mutex _mutex;

  uint8_t _octet = 0;
  uint16_t _currentSample = 0;
  uint8_t _bitCounter = 0;
  int16_t _threshold = 0;

public:
  void feed(const int16_t *samples, uint32_t count);
  std::vector<uint8_t> extract();
  size_t available() const;
  
  void setThreshold(int16_t threshold) { _threshold = threshold; }
};
