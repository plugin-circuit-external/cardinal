// The module's side of ../common/RackSync.hpp. Everything here runs on the main thread, next to the audio thread as
// Rack's own window does: whatever changes the rack goes through the engine's locked functions.
#include "../common/RackSync.hpp"

#include <plugin.hpp>
#include "DspPatch.hpp"
#include "plugin.h"

#include "../../src/CardinalCommon.hpp"
#include "../../src/CardinalPluginContext.hpp"

using namespace rack;
using namespace racksync;

namespace
{
class RackSync : public wclap_dpf::PageExtension
{
public:
    explicit RackSync(CardinalPluginContext* c) : context(c), manager(static_cast<DspPatch*>(c->patch)) {}

    void opened(const Send& send) override { sendPatch(send); }
    void stateLoaded(const Send& send) override { sendPatch(send); }

    void receive(uint8_t type, const uint8_t* data, size_t size, const Send& send) override
    {
        const Scope scope(context);
        if (size == 0 || data[0] != manager->generation)
            return;
        const auto* const end = data + size;
        ++data;
        auto* const engine = context->engine;
        try
        {
            switch (type)
            {
                case addModule: withJson(data, end, [&](json_t* rootJ) { add(rootJ); }); break;
                case removeModule:
                    if (auto* const module = engine->getModule(take<int64_t>(data, end)))
                    {
                        known.erase(module->id);
                        manager->layout.modules.erase(module->id);
                        removeCablesOf(module);
                        engine->removeModule(module);
                        delete module;
                    }
                    break;
                case addCable: withJson(data, end, [&](json_t* rootJ) { connect(rootJ); }); break;
                case removeCable:
                    if (auto* const cable = engine->getCable(take<int64_t>(data, end)))
                    {
                        manager->layout.cables.erase(cable->id);
                        engine->removeCable(cable);
                        delete cable;
                    }
                    break;
                case params:
                    while (size_t(end - data) >= sizeof(ParamRecord))
                        set(take<ParamRecord>(data, end));
                    break;
                case moduleData:
                    withJson(data, end, [&](json_t* rootJ)
                    {
                        if (auto* const module = engine->getModule(json_integer_value(json_object_get(rootJ, "id"))))
                        {
                            applyData(*engine, *module, rootJ);
                            // Its samples came just before: modules read them when they are added
                            if (newFiles.erase(module->id) != 0)
                                module->onAdd(engine::Module::AddEvent());
                            known[module->id].data = dataOf(*engine, *module);
                        }
                    });
                    break;
                case layout: withJson(data, end, [&](json_t* rootJ) { arrange(rootJ); }); break;
                case file:
                {
                    int64_t module = -1;
                    if (storage.receive(data, size_t(end - data), module))
                        newFiles.insert(module);
                    break;
                }
                case control:
                    if (auto* const module = engine->getModule(take<int64_t>(data, end)))
                        if (const auto it = codecs().find(module->model); it != codecs().end() && it->second.control)
                        {
                            Archive archive(data, size_t(end - data));
                            it->second.control(*module, archive);
                        }
                    break;
                case resetModule:
                    if (auto* const module = engine->getModule(take<int64_t>(data, end)))
                        engine->resetModule(module);
                    break;
                default: break;
            }
        }
        catch (const std::exception& e)
        {
            // The racks differ now: start again from the one that is heard
            WARN("Rack sync: %s", e.what());
            sendPatch(send);
        }
    }

    void update(const Send& send) override
    {
        const Scope scope(context);
        const uint8_t generation = manager->generation;
        const auto ids = context->engine->getModuleIds();
        std::vector<uint8_t> paramFrame { generation }, lightFrame { generation }, portFrame { generation }, displayFrame { generation };

        for (const auto id : ids)
        {
            auto* const module = context->engine->getModule(id);
            auto& last = known[id];

            last.params.resize(module->params.size(), NAN);
            for (size_t i = 0; i < module->params.size(); ++i)
            {
                // While a value glides, only its target counts, and the page knows that one
                const float value = context->engine->getParamSmoothValue(module, int(i));
                if (value != last.params[i])
                    append(paramFrame, ParamRecord { id, uint32_t(i), last.params[i] = value });
            }

            std::vector<uint8_t> values(module->lights.size());
            for (size_t i = 0; i < values.size(); ++i)
                values[i] = quantise(module->lights[i].getBrightness());
            if (values != last.lights)
            {
                append(lightFrame, id);
                append(lightFrame, uint16_t(values.size()));
                lightFrame.insert(lightFrame.end(), values.begin(), values.end());
                last.lights = std::move(values);
            }

            for (size_t i = 0; i < module->inputs.size(); ++i)
                addPort(portFrame, last.ports[{ false, i }], id, false, i, module->inputs[i]);
            for (size_t i = 0; i < module->outputs.size(); ++i)
                addPort(portFrame, last.ports[{ true, i }], id, true, i, module->outputs[i]);

            if (const auto it = codecs().find(module->model); it != codecs().end() && it->second.display)
            {
                std::vector<uint8_t> bytes;
                Archive archive(bytes);
                it->second.display(*module, archive);
                if (bytes != last.display)
                {
                    append(displayFrame, id);
                    append(displayFrame, uint32_t(bytes.size()));
                    displayFrame.insert(displayFrame.end(), bytes.begin(), bytes.end());
                    last.display = std::move(bytes);
                }
            }
        }

        // One module each time: writing its JSON takes longer than all of the above
        if (!ids.empty())
        {
            next = (next + 1) % ids.size();
            auto* const module = context->engine->getModule(ids[next]);
            auto data = dataOf(*context->engine, *module);
            auto& last = known[ids[next]].data;
            if (data != last)
            {
                last = std::move(data);
                std::vector<uint8_t> frame { generation };
                frame.insert(frame.end(), last.begin(), last.end());
                send(moduleData, frame.data(), frame.size());
            }
        }

        for (const auto& [type, frame] : { std::pair(params, &paramFrame), std::pair(lights, &lightFrame), std::pair(ports, &portFrame),
                                           std::pair(display, &displayFrame) })
            if (frame->size() > 1)
                send(type, frame->data(), frame->size());
    }

private:
    struct Scope
    {
        explicit Scope(CardinalPluginContext* c) { contextSet(c); }
        ~Scope() { contextSet(nullptr); }
    };

    /** What the page has. */
    struct Known
    {
        std::vector<float> params;
        std::vector<uint8_t> lights, display;
        std::map<std::pair<bool, size_t>, std::vector<uint8_t>> ports;
        std::string data;
    };

    template <typename Function>
    static void withJson(const uint8_t* data, const uint8_t* end, Function function)
    {
        json_t* const rootJ = parse(data, size_t(end - data));
        if (rootJ == nullptr)
            throw Exception("a frame is not JSON");
        DEFER({ json_decref(rootJ); });
        function(rootJ);
    }

    void sendPatch(const Send& send)
    {
        const Scope scope(context);
        ++manager->generation;
        known.clear();
        storage.clear();
        newFiles.clear();

        context->engine->prepareSave();
        for (const auto id : context->engine->getModuleIds())
            storage.sendFiles(manager->generation, id, send);

        const auto text = toText(manager->toJson());
        for (size_t offset = 0; offset < text.size(); offset += partSize)
        {
            std::vector<uint8_t> frame { manager->generation };
            append(frame, uint32_t(text.size()));
            frame.insert(frame.end(), text.begin() + long(offset), text.begin() + long(std::min(text.size(), offset + partSize)));
            send(racksync::patch, frame.data(), frame.size());
        }
        for (const auto id : context->engine->getModuleIds())
        {
            auto* const module = context->engine->getModule(id);
            auto& last = known[id];
            for (size_t i = 0; i < module->params.size(); ++i)
                last.params.push_back(context->engine->getParamSmoothValue(module, int(i)));
            last.data = dataOf(*context->engine, *module);
        }
    }

    void add(json_t* const moduleJ)
    {
        auto* const model = plugin::modelFromJson(moduleJ);
        auto* const module = model->createModule();
        try
        {
            module->fromJson(moduleJ);
        }
        catch (...)
        {
            delete module;
            throw;
        }
        const auto id = module->id;
        context->engine->addModule(module);
        newFiles.erase(id);
        if (module->id != id)
            throw Exception("module %lld exists already", (long long) id);
        double x = 0.0, y = 0.0;
        json_unpack(json_object_get(moduleJ, "pos"), "[F, F]", &x, &y);
        manager->layout.modules[id] = { x, y };
        auto& last = known[id] = {};
        for (auto& param : module->params)
            last.params.push_back(param.getValue());
        last.data = dataOf(*context->engine, *module);
    }

    void connect(json_t* const cableJ)
    {
        auto* const cable = new engine::Cable;
        try
        {
            cable->fromJson(cableJ);
        }
        catch (...)
        {
            delete cable;
            throw;
        }
        context->engine->addCable(cable);
        if (!context->engine->hasCable(cable))
        {
            delete cable;
            throw Exception("a cable could not be added");
        }
        if (const char* const color = json_string_value(json_object_get(cableJ, "color")))
            manager->layout.cables[cable->id] = color;
    }

    void removeCablesOf(engine::Module* const module)
    {
        for (const auto id : context->engine->getCableIds())
            if (auto* const cable = context->engine->getCable(id); cable->inputModule == module || cable->outputModule == module)
            {
                context->engine->removeCable(cable);
                delete cable;
            }
    }

    void set(const ParamRecord& record)
    {
        auto* const module = context->engine->getModule(record.module);
        if (module == nullptr || record.param >= module->params.size() || !std::isfinite(record.value))
            return;
        // Knobs glide as they do under Rack's own mouse
        if (module->paramQuantities[record.param]->smoothEnabled)
            context->engine->setParamSmoothValue(module, int(record.param), record.value);
        else
            context->engine->setParamValue(module, int(record.param), record.value);
        auto& last = known[record.module].params;
        last.resize(module->params.size(), NAN);
        last[record.param] = record.value;
    }

    void arrange(json_t* const rootJ)
    {
        manager->readLayout(rootJ);
        size_t i;
        json_t* itemJ;
        json_array_foreach(json_object_get(rootJ, "modules"), i, itemJ)
        {
            if (auto* const module = context->engine->getModule(json_integer_value(json_object_get(itemJ, "id"))))
            {
                // The engine follows the numbers at the start of its next block
                module->leftExpander.moduleId = json_integer_value(json_object_get(itemJ, "leftModuleId"));
                module->rightExpander.moduleId = json_integer_value(json_object_get(itemJ, "rightModuleId"));
            }
        }
    }

    static void addPort(std::vector<uint8_t>& frame, std::vector<uint8_t>& last, int64_t id, bool output, size_t index, engine::Port& port)
    {
        PortRecord record { id, output, uint8_t(index), uint8_t(std::min(port.getChannels(), int(PORT_MAX_CHANNELS))),
                            { quantise(port.plugLights[0].getBrightness()), quantise(port.plugLights[1].getBrightness()), quantise(port.plugLights[2].getBrightness()) }, {} };
        std::vector<uint8_t> bytes;
        append(bytes, record);
        for (int c = 0; c < record.channels; ++c)
            append(bytes, port.getVoltage(c));
        if (bytes != last && (record.channels != 0 || !last.empty()))
        {
            frame.insert(frame.end(), bytes.begin(), bytes.end());
            last = std::move(bytes);
        }
    }

    CardinalPluginContext* const context;
    DspPatch* const manager;
    std::map<int64_t, Known> known;
    Storage storage;
    std::set<int64_t> newFiles;
    size_t next = 0;
};
} // namespace

std::unique_ptr<wclap_dpf::PageExtension> wclap_dpf::createPageExtension(DISTRHO_NAMESPACE::Plugin& plugin)
{
    return std::make_unique<RackSync>(static_cast<DISTRHO_NAMESPACE::CardinalBasePlugin&>(plugin).context);
}
