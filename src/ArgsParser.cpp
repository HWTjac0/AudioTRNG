#include "ArgsParser.hpp"
#include <algorithm>
#include <optional>
#include <ranges>
#include <span>
#include <string_view>

ArgsParser::ArgsParser(int argc, char **argv) {
  auto argv_buffer = std::span(argv, argc);
  for (auto arg : argv_buffer) {
    _tokens.push_back(arg);
  }
}
std::optional<std::string_view>
ArgsParser::getCmdOption(const std::string_view option) const {
  auto flag = std::ranges::find(_tokens, option);
  if (flag != _tokens.end() and ++flag != _tokens.end()) {
    return *flag;
  }
  return std::nullopt;
}

bool ArgsParser::isFlagPresent(const std::string_view flag) const {
  return std::ranges::find(_tokens, flag) != _tokens.end();
}
