#include "ArgsParser.hpp"
#include "Audio.hpp"
#include "EntropyCollector.hpp"
#include "Histogram.hpp"
#include "Hyperchaos.hpp"
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <optional>
#include <print>
#include <string>
#include <system_error>
#include <thread>

template <typename T> std::optional<T> to_num(const std::string_view str) {
  T value;
  auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value);
  if (ec == std::errc{} && ptr == str.data() + str.size()) {
    return value;
  }
  return std::nullopt;
}

void print_help() {
  std::println(std::cerr,
               "Audio RNG - Entropy Collector & Hyperchaos Generator");
  std::println(std::cerr, "Usage: audio_rng [options]");
  std::println(std::cerr, "Options:");
  std::println(std::cerr, "  -h, --help      Show this help message");
  std::println(std::cerr,
               "  -l              List available audio capture devices");
  std::println(std::cerr,
               "  -d <id>         Select capture device by ID (default: 0)");
  std::println(std::cerr,
               "  -n <number>     Set sample limit (default: 100000)");
  std::println(std::cerr,
               "  -g <threshold>  Set noise gate threshold (default: 0)");
  std::println(std::cerr, "  -p              Enable pipe mode (CSV output to "
                          "stdout: raw,processed)");
  std::println(std::cerr, "  -o <file>       Save raw entropy data to file");
  std::println(std::cerr,
               "  -f <file>       Save processed hyperchaos data to file");
  std::println(std::cerr, "  --no-hist       Disable visual histogram display");
  std::println(std::cerr, "  --binary        Output raw binary data to files "
                          "(useful for NIST STS)");
}

template <typename T, uint8_t B>
void data_callback(ma_device *pDevice, void *pOutput, const void *pInput,
                   ma_uint32 frameCount) {
  if (pInput) {
    auto *collector = static_cast<EntropyCollector *>(pDevice->pUserData);
    collector->feed<T>(static_cast<const T *>(pInput), frameCount, B);
  }
}

int main(int argc, char *argv[]) {
  ArgsParser input(argc, argv);

  if (input.isFlagPresent("-h") || input.isFlagPresent("--help")) {
    print_help();
    return EXIT_SUCCESS;
  }

  Audio audio;
  EntropyCollector collector;
  Histogram histogram;
  Hyperchaos hyperchaos;

  if (audio.init() != MA_SUCCESS) {
    std::cerr << "Couldnt initialize context" << std::endl;
    return EXIT_FAILURE;
  }

  if (audio.setupDevices() != MA_SUCCESS) {
    std::cerr << "Couldnt get devices" << std::endl;
    return EXIT_FAILURE;
  }

  if (input.isFlagPresent("-l")) {
    const auto &captureDevices = audio.getCaptureDevices();
    for (size_t i = 0; i < captureDevices.count; ++i) {
      if (i == 0)
        std::print(std::cerr, "(DEFAULT) ");
      std::println(std::cerr, "{} - {}", i, captureDevices.info[i].name);
    }
    return EXIT_SUCCESS;
  }

  bool pipeMode = input.isFlagPresent("-p");
  bool showHistogram = !input.isFlagPresent("--no-hist");
  bool binaryMode = input.isFlagPresent("--binary");
  auto rawFilePath = input.getCmdOption("-o");
  auto procFilePath = input.getCmdOption("-f");

  std::ofstream rawFile, procFile;
  auto openMode = std::ios::app;
  if (binaryMode)
    openMode |= std::ios::binary;

  if (rawFilePath)
    rawFile.open(std::string(*rawFilePath), openMode);
  if (procFilePath)
    procFile.open(std::string(*procFilePath), openMode);

  int deviceNum = 0;
  if (auto opt = input.getCmdOption("-d")) {
    if (auto val = to_num<int>(*opt))
      deviceNum = *val;
  }

  uint64_t sampleLimit = 100000;
  if (auto opt = input.getCmdOption("-n")) {
    if (auto val = to_num<uint64_t>(*opt))
      sampleLimit = *val;
  }

  if (auto opt = input.getCmdOption("-g")) {
    if (auto val = to_num<int16_t>(*opt))
      collector.setThreshold(*val);
  }

  if (audio.startCapture(data_callback<uint8_t, 3>, &collector, deviceNum,
                         ma_format_u8) != MA_SUCCESS) {
    std::cerr << "Couldn't start capture" << std::endl;
    return EXIT_FAILURE;
  }

  uint64_t totalBytesSaved = 0;
  uint64_t bytes_Skipped = 0;
  const uint64_t threshold = 10000;
  std::array<uint8_t, 8> hyperBuffer{};
  size_t hyperBufferCount = 0;

  if (pipeMode)
    std::println("raw,processed");

  while (totalBytesSaved < sampleLimit) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    auto data = collector.extract();

    if (!data.empty()) {
      histogram.update(data);

      if (bytes_Skipped < threshold) {
        bytes_Skipped += data.size();
        continue;
      }

      size_t bytesToWrite =
          std::min<size_t>(data.size(), sampleLimit - totalBytesSaved);

      for (size_t i = 0; i < bytesToWrite; ++i) {
        uint8_t raw = data[i];
        hyperBuffer[hyperBufferCount++] = raw;

        if (hyperBufferCount == 8) {
          auto hyperResult = hyperchaos.processBatch(hyperBuffer);

          for (size_t j = 0; j < 8; ++j) {
            if (pipeMode)
              std::println("{},{}", hyperBuffer[j], hyperResult[j]);

            if (rawFile.is_open()) {
              if (binaryMode)
                rawFile.put(static_cast<char>(hyperBuffer[j]));
              else
                rawFile << static_cast<int>(hyperBuffer[j]) << "\n";
            }

            if (procFile.is_open()) {
              if (binaryMode)
                procFile.put(static_cast<char>(hyperResult[j]));
              else
                procFile << static_cast<int>(hyperResult[j]) << "\n";
            }
          }
          hyperBufferCount = 0;
        }
      }
      if (rawFile.is_open())
        rawFile.flush();
      if (procFile.is_open())
        procFile.flush();
      totalBytesSaved += bytesToWrite;
    }

    if (showHistogram) {
      histogram.display();
    }
  }

  return EXIT_SUCCESS;
}
