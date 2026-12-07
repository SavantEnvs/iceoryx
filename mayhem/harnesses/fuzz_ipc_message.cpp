// RouDi unix-domain-socket control messages: the comma-separated IpcMessage wire format, the message
// type lookup, and the per-element integer/serialized-struct decoding RouDi applies to them.
#include "iceoryx_posh/capro/service_description.hpp"
#include "iceoryx_posh/internal/runtime/ipc_interface_base.hpp"
#include "iceoryx_posh/internal/runtime/ipc_message.hpp"
#include "iceoryx_posh/version/version_info.hpp"
#include "iox/detail/convert.hpp"
#include "iox/detail/serialization.hpp"
#include <cstddef>
#include <cstdint>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    iox::runtime::IpcMessage message(std::string(reinterpret_cast<const char*>(data), size));
    if (!message.isValid())
    {
        return 0;
    }
    const uint32_t n = message.getNumberOfElements();
    for (uint32_t i = 0; i < n; ++i)
    {
        const std::string element = message.getElementAtIndex(i);
        if (i == 0)
        {
            volatile auto type = iox::runtime::stringToIpcMessageType(element.c_str());
            (void)type;
        }
        volatile bool ok = iox::convert::from_string<uint32_t>(element.c_str()).has_value();
        ok = iox::convert::from_string<int64_t>(element.c_str()).has_value();
        iox::Serialization serialized(element);
        ok = iox::capro::ServiceDescription::deserialize(serialized).has_value();
        ok = iox::version::VersionInfo(serialized).isValid();
        (void)ok;
    }
    return 0;
}
