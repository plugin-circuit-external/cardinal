#include "RackSync.hpp"

#include <patch.hpp>
#include <system.hpp>

using namespace rack;

namespace racksync
{
std::map<const plugin::Model*, Codec>& codecs()
{
    static std::map<const plugin::Model*, Codec> map;
    return map;
}

std::string toText(json_t* const owned)
{
    if (owned == nullptr)
        return {};
    char* const text = json_dumps(owned, JSON_COMPACT);
    std::string result(text != nullptr ? text : "");
    std::free(text);
    json_decref(owned);
    return result;
}

json_t* parse(const uint8_t* const data, const size_t size)
{
    json_error_t error;
    return json_loadb(reinterpret_cast<const char*>(data), size, 0, &error);
}

std::string dataOf(engine::Engine& engine, engine::Module& module)
{
    json_t* const moduleJ = engine.moduleToJson(&module);
    json_t* const dataJ = json_object_get(moduleJ, "data");
    json_t* const rootJ = json_object();
    json_object_set_new(rootJ, "id", json_integer(module.id));
    json_object_set_new(rootJ, "bypass", json_boolean(module.isBypassed()));
    if (dataJ != nullptr)
        json_object_set(rootJ, "data", dataJ);
    json_decref(moduleJ);
    return toText(rootJ);
}

void applyData(engine::Engine& engine, engine::Module& module, json_t* const rootJ)
{
    if (json_t* const dataJ = json_object_get(rootJ, "data"))
    {
        // Only the data: everything else has its own frame
        json_t* const moduleJ = json_object();
        json_object_set_new(moduleJ, "plugin", json_string(module.model->plugin->slug.c_str()));
        json_object_set_new(moduleJ, "model", json_string(module.model->slug.c_str()));
        json_object_set(moduleJ, "data", dataJ);
        engine.moduleFromJson(&module, moduleJ);
        json_decref(moduleJ);
    }
    engine.bypassModule(&module, json_is_true(json_object_get(rootJ, "bypass")));
}

static std::string storageOf(int64_t module)
{
    return system::join(APP->patch->autosavePath, "modules", std::to_string(module));
}

void Storage::sendFiles(const uint8_t generation, const int64_t module, const Send& send)
{
    const auto folder = storageOf(module);
    if (!system::isDirectory(folder))
        return;
    for (const auto& path : system::getEntries(folder, -1))
    {
        if (!system::isFile(path))
            continue;
        auto data = system::readFile(path);
        const auto it = known.find(path);
        if (it != known.end() && it->second == data)
            continue;
        const auto name = path.substr(folder.size() + 1);
        for (size_t offset = 0; offset == 0 || offset < data.size(); offset += partSize)
        {
            const auto length = std::min(partSize, data.size() - offset);
            std::vector<uint8_t> frame { generation };
            append(frame, FileHeader { module, uint32_t(offset), uint32_t(data.size()), uint32_t(name.size()), 0 });
            frame.insert(frame.end(), name.begin(), name.end());
            frame.insert(frame.end(), data.begin() + long(offset), data.begin() + long(offset + length));
            send(file, frame.data(), frame.size());
        }
        known[path] = std::move(data);
    }
}

bool Storage::receive(const uint8_t* data, const size_t size, int64_t& module)
{
    const auto* const end = data + size;
    const auto header = take<FileHeader>(data, end);
    if (header.pathLength > size_t(end - data) || header.total > (256u << 20))
        return false;
    const std::string name(reinterpret_cast<const char*>(data), header.pathLength);
    data += header.pathLength;
    if (name.empty() || name[0] == '/' || name.find("..") != std::string::npos)
        return false;
    const auto path = system::join(storageOf(header.module), name);
    auto& part = incoming[path];
    if (header.offset == 0)
        part.clear();
    if (part.size() != header.offset)
        return false;
    part.insert(part.end(), data, end);
    if (part.size() < header.total)
        return false;
    system::createDirectories(system::getDirectory(path));
    system::writeFile(path, part);
    known[path] = std::move(part);
    incoming.erase(path);
    module = header.module;
    return true;
}
} // namespace racksync
