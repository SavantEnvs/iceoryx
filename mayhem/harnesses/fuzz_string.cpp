// iox::string<N> (the fixed-capacity string every iceoryx name, path and message field is held in)
// and the semantic strings built on it (FileName, FilePath, Path) that validate user-supplied names.
// The input is a sequence of operations; all positions and counts come from the input, because the
// string API checks them itself (string.inl: insert/substr return false/nullopt when out of range).
#include "iox/file_name.hpp"
#include "iox/file_path.hpp"
#include "iox/path.hpp"
#include "iox/string.hpp"
#include <fuzzer/FuzzedDataProvider.h>
#include <cstddef>
#include <cstdint>
#include <string>

namespace
{
template <typename S>
void useSemantic(S& s, const iox::string<100>& payload, FuzzedDataProvider& fdp)
{
    switch (fdp.ConsumeIntegralInRange<int>(0, 2))
    {
    case 0:
        (void)s.append(payload);
        break;
    case 1:
        (void)s.insert(fdp.ConsumeIntegral<uint8_t>(), payload, fdp.ConsumeIntegral<uint8_t>());
        break;
    default:
        (void)(s == payload);
        break;
    }
    volatile auto size = s.size();
    (void)size;
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    FuzzedDataProvider fdp(data, size);
    iox::string<10> small;
    iox::string<100> big;
    while (fdp.remaining_bytes() > 0)
    {
        const int op = fdp.ConsumeIntegralInRange<int>(0, 12);
        const uint64_t pos = fdp.ConsumeIntegral<uint8_t>();
        const uint64_t count = fdp.ConsumeIntegral<uint8_t>();
        const std::string raw = fdp.ConsumeRandomLengthString(128);
        const iox::string<100> payload(iox::TruncateToCapacity, raw.c_str(), raw.size());
        switch (op)
        {
        case 0:
            (void)big.insert(pos, payload, count);
            break;
        case 1:
            (void)small.insert(pos, payload, count);
            break;
        case 2:
            big.append(iox::TruncateToCapacity, payload);
            break;
        case 3:
            (void)small.unsafe_append(payload);
            break;
        case 4: {
            auto sub = big.substr(pos, count);
            if (sub.has_value())
            {
                small = iox::string<10>(iox::TruncateToCapacity, sub->c_str(), sub->size());
            }
            break;
        }
        case 5:
            (void)big.find(payload, pos);
            (void)big.find_first_of(payload, pos);
            (void)big.find_last_of(payload, pos);
            break;
        case 6:
            (void)small.unsafe_assign(raw.c_str());
            break;
        case 7:
            (void)big.compare(payload);
            (void)small.compare(big);
            break;
        case 8: {
            auto name = iox::FileName::create(payload);
            if (name.has_value())
            {
                useSemantic(name.value(), payload, fdp);
            }
            break;
        }
        case 9: {
            auto path = iox::FilePath::create(payload);
            if (path.has_value())
            {
                useSemantic(path.value(), payload, fdp);
            }
            break;
        }
        case 10: {
            auto path = iox::Path::create(payload);
            if (path.has_value())
            {
                useSemantic(path.value(), payload, fdp);
            }
            break;
        }
        case 11:
            big.clear();
            break;
        default:
            (void)big.unsafe_assign(raw.c_str());
            break;
        }
    }
    return 0;
}
