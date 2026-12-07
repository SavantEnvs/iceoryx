// The length-prefixed "N:value" Serialization format RouDi and runtimes exchange, and every struct
// that is deserialized from it (ServiceDescription, VersionInfo, Publisher/Subscriber/Client/Server
// options).
#include "iceoryx_posh/capro/service_description.hpp"
#include "iceoryx_posh/popo/client_options.hpp"
#include "iceoryx_posh/popo/publisher_options.hpp"
#include "iceoryx_posh/popo/server_options.hpp"
#include "iceoryx_posh/popo/subscriber_options.hpp"
#include "iceoryx_posh/version/version_info.hpp"
#include "iox/detail/serialization.hpp"
#include <cstddef>
#include <cstdint>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const iox::Serialization serialized(std::string(reinterpret_cast<const char*>(data), size));
    volatile bool ok = iox::capro::ServiceDescription::deserialize(serialized).has_value();
    ok = iox::version::VersionInfo(serialized).isValid();
    ok = iox::popo::PublisherOptions::deserialize(serialized).has_value();
    ok = iox::popo::SubscriberOptions::deserialize(serialized).has_value();
    ok = iox::popo::ClientOptions::deserialize(serialized).has_value();
    ok = iox::popo::ServerOptions::deserialize(serialized).has_value();
    uint32_t a{0};
    int64_t b{0};
    std::string c;
    bool d{false};
    ok = serialized.extract(a, b, c, d);
    for (unsigned int i = 0; i < 4; ++i)
    {
        ok = serialized.getNth(i, c);
    }
    (void)ok;
    return 0;
}
