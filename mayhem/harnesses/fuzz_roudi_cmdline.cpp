// The iox-roudi command line (getopt_long): CmdLineParserConfigFileOption::parse, which decodes the
// domain id, unique RouDi id, monitoring mode, log level, kill delay, compatibility check and config
// file path. NUL-separated input -> argv.
#include "iceoryx_posh/roudi/roudi_cmd_line_parser_config_file_option.hpp"
#include <cstddef>
#include <cstdint>
#include <getopt.h>
#include <iostream>
#include <string>
#include <vector>

namespace
{
struct SilenceStdout
{
    SilenceStdout() { std::cout.rdbuf(nullptr); } // --help / --version text; output only
};
const SilenceStdout silence;
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::vector<std::string> args{"iox-roudi"};
    std::string current;
    for (size_t i = 0; i < size && args.size() < 64; ++i)
    {
        if (data[i] == 0)
        {
            args.push_back(current);
            current.clear();
        }
        else
        {
            current.push_back(static_cast<char>(data[i]));
        }
    }
    args.push_back(current);
    std::vector<char*> argv;
    for (auto& a : args)
    {
        argv.push_back(&a[0]);
    }
    argv.push_back(nullptr);

    optind = 0; // getopt keeps its position in a global: reset so each input is parsed from argv[1]
    opterr = 0;
    iox::config::CmdLineParserConfigFileOption parser;
    auto result = parser.parse(static_cast<int>(args.size()), argv.data());
    if (result.has_value())
    {
        volatile auto len = result.value().configFilePath.size();
        (void)len;
    }
    return 0;
}
