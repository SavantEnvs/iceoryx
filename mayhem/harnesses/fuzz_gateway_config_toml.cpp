// Gateway TOML config file (gateway_config.toml): cpptoml + TomlGatewayConfigParser validation.
#include "iceoryx_posh/gateway/toml_gateway_config_parser.hpp"
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::istringstream stream(std::string(reinterpret_cast<const char*>(data), size));
    auto result = iox::config::TomlGatewayConfigParser::parse(stream);
    if (result.has_value())
    {
        for (const auto& service : result.value().m_configuredServices)
        {
            volatile auto len = service.m_serviceDescription.getServiceIDString().size();
            (void)len;
        }
    }
    return 0;
}
