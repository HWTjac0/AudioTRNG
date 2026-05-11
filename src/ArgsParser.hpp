#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
//
// See https://stackoverflow.com/a/868894
//
class ArgsParser {

  std::vector<std::string_view> _tokens;

public:
  ArgsParser(int argc, char **argv);

  std::optional<std::string_view>
  getCmdOption(const std::string_view option) const;

  bool isFlagPresent(const std::string_view flag) const;
};
