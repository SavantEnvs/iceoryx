// RouDi TOML config file (roudi_config.toml): cpptoml + TomlRouDiConfigFileProvider validation.
#include "iceoryx_posh/roudi/roudi_config_toml_file_provider.hpp"
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::istringstream stream(std::string(reinterpret_cast<const char*>(data), size));
    auto result = iox::config::TomlRouDiConfigFileProvider::parse(stream);
    if (result.has_value())
    {
        const iox::mepoo::SegmentConfig& segments = result.value();
        volatile auto count = segments.m_sharedMemorySegments.size();
        (void)count;
    }
    return 0;
}
