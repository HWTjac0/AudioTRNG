#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <span>

class Histogram {
  std::array<uint64_t, 256> _counts{};
  uint64_t _totalSamples = 0;

public:
  void update(std::span<const uint8_t> data);
  double calculateEntropy() const;
  void display() const;
  
  uint64_t totalSamples() const { return _totalSamples; }
};
