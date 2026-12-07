// iox::cli command-line parser: NUL-separated input -> argv, parsed against an option set with
// switches, optional and required typed options, then every value read back through
// Arguments::get<T> (convert::from_string).
#include "iox/cli/command_line_parser.hpp"
#include "iox/cli/option_definition.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace
{
struct SilenceStdout
{
    SilenceStdout() { std::cout.rdbuf(nullptr); } // help text on every parse error; output only
};
const SilenceStdout silence;
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::vector<std::string> args{"fuzz_cli_parser"};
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

    // A parse failure calls this callback; the default would std::abort(), which is the intended
    // behaviour of a CLI tool, not a defect, so the harness records it and returns.
    bool failed = false;
    iox::cli::OptionDefinition options("fuzzed program", [&failed] { failed = true; });
    options.addSwitch('v', "verbose", "switch")
        .addOptional('n', "number", "uint", "uint64", "12")
        .addOptional('s', "signed", "int", "int32", "-3")
        .addOptional('f', "float", "float", "float", "1.5")
        .addOptional('\0', "name", "string", "string", "default")
        .addRequired('r', "required", "required", "uint8");

    auto parsed = iox::cli::parseCommandLineArguments(options, static_cast<int>(args.size()), argv.data());
    if (!failed)
    {
        volatile bool ok = parsed.isSwitchSet("verbose");
        ok = parsed.get<uint64_t>("number").has_value();
        ok = parsed.get<int32_t>("signed").has_value();
        ok = parsed.get<float>("float").has_value();
        ok = parsed.get<iox::string<100>>("name").has_value();
        ok = parsed.get<uint8_t>("required").has_value();
        (void)ok;
    }
    return 0;
}
