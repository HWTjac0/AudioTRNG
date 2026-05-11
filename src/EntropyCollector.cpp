#include "EntropyCollector.hpp"

void EntropyCollector::feed(const int16_t *samples, uint32_t count)
{
  std::lock_guard<std::mutex> lock(_mutex);
  for (uint32_t i = 0; i < count; i++)
  {
    _currentSample = static_cast<uint16_t>(samples[i]);

    // Wyciągamy 3 najmniej znaczące bity (LSB)
    for (short b = 2; b >= 0; b--)
    {
      uint8_t bit = (_currentSample >> b) & 1;
      _octet = (_octet << 1) | bit;
      _bitCounter++;

      if (_bitCounter == 8)
      {
        _pool.push_back(_octet);
        _octet = 0;
        _bitCounter = 0;
      }
    }
  }
}

std::vector<uint8_t> EntropyCollector::extract()
{
  std::lock_guard<std::mutex> lock(_mutex);
  return std::move(_pool); // Pool jest czyszczony po move
}

size_t EntropyCollector::available() const
{
  std::lock_guard<std::mutex> lock(_mutex);
  return _pool.size();
}
