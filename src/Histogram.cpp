#include "Histogram.hpp"
#include <cmath>
#include <iostream>
#include <print>
#include <algorithm>

void Histogram::update(std::span<const uint8_t> data) {
  for (uint8_t byte : data) {
    _counts[byte]++;
    _totalSamples++;
  }
}

double Histogram::calculateEntropy() const {
  double entropy = 0.0;
  if (_totalSamples == 0)
    return 0.0;

  for (uint64_t count : _counts) {
    if (count > 0) {
      double p = static_cast<double>(count) / _totalSamples;
      entropy -= p * std::log2(p);
    }
  }
  return entropy;
}

void Histogram::display() const {
  if (_totalSamples == 0)
    return;

  double entropy = calculateEntropy();

  std::print(std::cerr, "\033[H\033[J");
  std::println(std::cerr, "Przetworzonych próbek: {}", _totalSamples);
  std::println(std::cerr, "Entropia: {:.4f} bitów na paczkę (Max: 8.0000)\n", entropy);

  for (size_t i = 0; i < _counts.size(); ++i) {
    double percentage = (double)_counts[i] / _totalSamples * 100.0;
    int barWidth = static_cast<int>(percentage);

    if (percentage < 0.01)
      continue;

    // Wyświetlanie binarne dla 8 bitów
    std::print(std::cerr, "{:08b} ({:3d}) | ", static_cast<uint8_t>(i), i);
    for (int k = 0; k < barWidth; ++k)
      std::print(std::cerr, "█");
    std::println(std::cerr, " {:.2f}%", percentage);
  }
}
