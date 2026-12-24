// Keeps two racks alike: the one in the module (it makes the sound, has no widgets) and the one in the page (it has the
// widgets, never processes). Both use Rack's own engine and patch code; each side compares its rack with what the other
// side is known to have and sends the differences.
//
//   page to module: what the user did    modules, cables, layout, parameters, module data, files, learn buttons
//   module to page: what processing did  parameters that modules move, lights, plug lights, meters and scopes, module data
//
// A session or preset replaces the module's rack: the page then gets the whole patch and drops its own.
#pragma once

#include "rack.hpp"

#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

namespace racksync
{
/** Types of the kit's frames, all little endian. Every payload starts with the generation (one byte): the number of
    whole patches the module has sent. The module ignores edits that were made to an older rack. */
enum Frame : uint8_t
{
    addModule = 64, // JSON of the module
    removeModule,   // i64 module
    addCable,       // JSON of the cable, with its colour
    removeCable,    // i64 cable
    params,         // n * ParamRecord, both ways
    moduleData,     // JSON { id, bypass, data }, both ways
    layout,         // JSON { modules: [{ id, pos, leftModuleId, rightModuleId }], cables: [{ id, color }], zoom, gridOffset }
    file,           // FileHeader, path in the patch storage, bytes; both ways
    patch,          // u32 total size, bytes: the whole patch in parts. The rack is replaced when all have arrived
    lights,         // n * (i64 module, u16 count, count * u8)
    ports,          // n * (PortRecord, channels * f32)
    display,        // n * (i64 module, u32 size, bytes)
    control,        // i64 module, bytes
    resetModule,    // i64 module
};

struct ParamRecord
{
    int64_t module;
    uint32_t param;
    float value;
};
static_assert(sizeof(ParamRecord) == 16);

struct FileHeader
{
    int64_t module;
    uint32_t offset, total;
    uint32_t pathLength, reserved;
};

struct PortRecord
{
    int64_t module;
    uint8_t output, port, channels, lights[3];
    uint8_t reserved[2];
};
static_assert(sizeof(PortRecord) == 16);

/** The largest part of a file or patch in one frame. */
constexpr size_t partSize = 256 * 1024;

/** Reads or writes plain values, so that one function describes both directions. */
class Archive
{
public:
    explicit Archive(std::vector<uint8_t>& target) : out(&target) {}
    Archive(const uint8_t* data, size_t size) : in(data), end(data + size) {}

    bool isReading() const { return out == nullptr; }

    template <typename T>
    void operator()(T& value)
    {
        static_assert(std::is_trivially_copyable_v<T>);
        if (out)
            out->insert(out->end(), reinterpret_cast<const uint8_t*>(&value), reinterpret_cast<const uint8_t*>(&value) + sizeof(T));
        else if (size_t(end - in) >= sizeof(T))
        {
            std::memcpy(&value, in, sizeof(T));
            in += sizeof(T);
        }
    }

private:
    std::vector<uint8_t>* out = nullptr;
    const uint8_t* in = nullptr;
    const uint8_t* end = nullptr;
};

/** What a module's widget shows or sets besides parameters, lights and JSON data. */
struct Codec
{
    std::function<void(rack::engine::Module&, Archive&)> display; // module to page
    std::function<void(rack::engine::Module&, Archive&)> control; // page to module
};
std::map<const rack::plugin::Model*, Codec>& codecs();

template <typename Module>
struct Register
{
    using Function = void (*)(Module&, Archive&);
    Register(const rack::plugin::Model* model, Function display, Function control = nullptr)
    {
        const auto wrap = [](Function f) -> std::function<void(rack::engine::Module&, Archive&)>
        {
            if (f == nullptr)
                return {};
            return [f](rack::engine::Module& m, Archive& a) { f(static_cast<Module&>(m), a); };
        };
        codecs()[model] = { wrap(display), wrap(control) };
    }
};

using Send = std::function<void(uint8_t, const void*, size_t)>;

std::string toText(json_t* owned);
json_t* parse(const uint8_t* data, size_t size);

/** { id, bypass, data } of a module, "" when it has neither. */
std::string dataOf(rack::engine::Engine&, rack::engine::Module&);
void applyData(rack::engine::Engine&, rack::engine::Module&, json_t* rootJ);

/** The files modules keep in the patch (samples, wavetables): sends what changed, stores what arrives. */
class Storage
{
public:
    /** Sends the module's files that the other side doesn't have. Call Engine::prepareSaveModule() before. */
    void sendFiles(uint8_t generation, int64_t module, const Send&);
    /** True when the file is complete. */
    bool receive(const uint8_t* payload, size_t size, int64_t& module);
    void clear() { known.clear(); incoming.clear(); }

private:
    std::map<std::string, std::vector<uint8_t>> known, incoming;
};

template <typename T>
void append(std::vector<uint8_t>& out, const T& value)
{
    static_assert(std::is_trivially_copyable_v<T>);
    out.insert(out.end(), reinterpret_cast<const uint8_t*>(&value), reinterpret_cast<const uint8_t*>(&value) + sizeof(T));
}

template <typename T>
T take(const uint8_t*& data, const uint8_t* end)
{
    T value {};
    if (size_t(end - data) >= sizeof(T))
        std::memcpy(&value, data, sizeof(T));
    data = size_t(end - data) >= sizeof(T) ? data + sizeof(T) : end;
    return value;
}

inline uint8_t quantise(float brightness)
{
    return uint8_t(std::lround(rack::math::clamp(brightness, 0.f, 1.f) * 255.f));
}
} // namespace racksync
