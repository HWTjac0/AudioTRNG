#include "EntropyCollector.hpp"

std::vector<uint8_t> EntropyCollector::extract() {
  std::lock_guard<std::mutex> lock(_mutex);
  return std::move(_pool);
}

size_t EntropyCollector::available() const {
  std::lock_guard<std::mutex> lock(_mutex);
  return _pool.size();
}
