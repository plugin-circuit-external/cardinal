// The page's side of ../common/RackSync.hpp: compares the rack on screen with what the module is known to have, once a
// frame, and puts what the module sends into the widgets' modules.
#include "../common/RackSync.hpp"
#include "editor.h"

#include <app/CableWidget.hpp>
#include <app/ModuleWidget.hpp>
#include <app/RackScrollWidget.hpp>
#include <app/RackWidget.hpp>
#include <app/Scene.hpp>
#include <history.hpp>
#include <patch.hpp>

#include "../../src/CardinalCommon.hpp"
#include "../../src/CardinalPluginContext.hpp"

using namespace rack;
using namespace racksync;

namespace
{
struct Place
{
    int64_t id;
    int x, y;
    int64_t left, right;
    bool operator==(const Place&) const = default;
};

/** What the module has. */
struct Known
{
    engine::Module* module = nullptr;
    std::vector<float> params;
    std::string data;
    std::vector<uint8_t> control;
};

struct KnownCable
{
    engine::Cable* cable = nullptr;
    std::string color;
};

struct Layout
{
    std::vector<Place> places;
    std::vector<std::string> colors;
    float zoom = 0.f, x = 0.f, y = 0.f;
    bool operator==(const Layout&) const = default;
};

CardinalPluginContext* context = nullptr;
bool hasPatch = false; // nothing is sent before the module's rack has replaced the template
uint8_t generation = 0;
std::map<int64_t, Known> known;
std::map<int64_t, KnownCable> knownCables;
Layout knownLayout;
Storage storage;
std::string incomingPatch;
std::set<int64_t> newFiles;
std::set<uint32_t> gestures;
size_t next = 0;

void sendJson(uint8_t type, const std::string& text)
{
    std::vector<uint8_t> frame { generation };
    frame.insert(frame.end(), text.begin(), text.end());
    wclap_dpf::sendToPlugin(type, frame.data(), frame.size());
}

void sendId(uint8_t type, int64_t id)
{
    std::vector<uint8_t> frame { generation };
    append(frame, id);
    wclap_dpf::sendToPlugin(type, frame.data(), frame.size());
}

void sendFiles(engine::Module& module)
{
    context->engine->prepareSaveModule(&module);
    storage.sendFiles(generation, module.id, wclap_dpf::sendToPlugin);
}

json_t* positionOf(int64_t id)
{
    auto* const widget = context->scene->rack->getModule(id);
    if (widget == nullptr)
        return json_pack("[i, i]", 0, 0);
    const auto pos = widget->box.pos.minus(app::RACK_OFFSET).div(app::RACK_GRID_SIZE).round();
    return json_pack("[i, i]", int(pos.x), int(pos.y));
}

std::string colorOf(int64_t cable)
{
    auto* const widget = context->scene->rack->getCable(cable);
    return widget != nullptr ? color::toHexString(widget->color) : std::string();
}

std::vector<float> paramsOf(engine::Module& module)
{
    std::vector<float> values;
    for (auto& param : module.params)
        values.push_back(param.getValue());
    return values;
}

std::vector<uint8_t> controlOf(engine::Module& module)
{
    std::vector<uint8_t> bytes;
    if (const auto it = codecs().find(module.model); it != codecs().end() && it->second.control)
    {
        Archive archive(bytes);
        it->second.control(module, archive);
    }
    return bytes;
}

Known stateOf(engine::Module& module) { return { &module, paramsOf(module), dataOf(*context->engine, module), controlOf(module) }; }

Layout currentLayout()
{
    Layout layout;
    for (const auto& [id, state] : known)
        if (auto* const widget = context->scene->rack->getModule(id))
        {
            const auto pos = widget->box.pos.minus(app::RACK_OFFSET).div(app::RACK_GRID_SIZE).round();
            layout.places.push_back({ id, int(pos.x), int(pos.y), state.module->leftExpander.moduleId, state.module->rightExpander.moduleId });
        }
    for (const auto& [id, state] : knownCables)
        layout.colors.push_back(colorOf(id));
    const auto offset = context->scene->rackScroll->getGridOffset();
    layout.zoom = context->scene->rackScroll->getZoom();
    layout.x = offset.x;
    layout.y = offset.y;
    return layout;
}

void sendLayout(const Layout& layout)
{
    json_t* const rootJ = json_object();
    json_t* const modulesJ = json_array();
    for (const auto& place : layout.places)
        json_array_append_new(modulesJ, json_pack("{s:I, s:[i, i], s:I, s:I}", "id", json_int_t(place.id), "pos", place.x, place.y,
                                                  "leftModuleId", json_int_t(place.left), "rightModuleId", json_int_t(place.right)));
    json_object_set_new(rootJ, "modules", modulesJ);
    json_t* const cablesJ = json_array();
    size_t i = 0;
    for (const auto& [id, state] : knownCables)
        json_array_append_new(cablesJ, json_pack("{s:I, s:s}", "id", json_int_t(id), "color", layout.colors[i++].c_str()));
    json_object_set_new(rootJ, "cables", cablesJ);
    json_object_set_new(rootJ, "zoom", json_real(layout.zoom));
    json_object_set_new(rootJ, "gridOffset", json_pack("[f, f]", layout.x, layout.y));
    sendJson(racksync::layout, toText(rootJ));
}

/** Host parameters move with the knobs they are mapped to: natively a mapping only works from host to knob, so the host
    can't record what the user does with the mouse and its own controls stay behind. */
void moveHostParameter(int64_t module, int param, float scaled)
{
    for (const auto& [id, state] : known)
    {
        if (state.module->model->slug != "HostParametersMap")
            continue;
        json_t* const rootJ = parse(reinterpret_cast<const uint8_t*>(state.data.data()), state.data.size());
        size_t i;
        json_t* mapJ;
        json_array_foreach(json_object_get(json_object_get(rootJ, "data"), "maps"), i, mapJ)
        {
            const auto host = json_integer_value(json_object_get(mapJ, "hostParamId"));
            if (host < 0 || host >= kModuleParameterCount || json_integer_value(json_object_get(mapJ, "moduleId")) != module
                || json_integer_value(json_object_get(mapJ, "paramId")) != param)
                continue;
            const float value = 10.f * (json_is_true(json_object_get(mapJ, "inverted")) ? 1.f - scaled : scaled);
            if (gestures.insert(uint32_t(host)).second)
                context->ui->editParameter(uint32_t(host), true);
            context->parameters[host] = value;
            context->ui->setParameterValue(uint32_t(host), value);
        }
        json_decref(rootJ);
    }
}

void readPatch()
{
    json_t* const rootJ = parse(reinterpret_cast<const uint8_t*>(incomingPatch.data()), incomingPatch.size());
    incomingPatch.clear();
    if (rootJ == nullptr)
    {
        WARN("Rack sync: the patch is not JSON");
        return;
    }
    context->patch->fromJson(rootJ);
    json_decref(rootJ);

    known.clear();
    knownCables.clear();
    newFiles.clear();
    for (const auto id : context->engine->getModuleIds())
        known[id] = stateOf(*context->engine->getModule(id));
    for (const auto id : context->engine->getCableIds())
        knownCables[id] = { context->engine->getCable(id), colorOf(id) };
    knownLayout = currentLayout();
    hasPatch = true;
}
} // namespace

void wclapSetUI(CardinalPluginContext* const c) { context = c; }

void wclapModuleReset(engine::Module* const module)
{
    if (hasPatch && known.count(module->id) != 0)
        sendId(resetModule, module->id);
}

void wclapSendRackChanges(CardinalPluginContext*)
{
    if (!hasPatch)
        return;
    auto* const engine = context->engine;
    const auto ids = engine->getModuleIds();
    const auto cableIds = engine->getCableIds();

    // Cables before the modules they hang on, and the other way round when they come
    for (auto it = knownCables.begin(); it != knownCables.end();)
    {
        if (engine->getCable(it->first) == it->second.cable)
        {
            ++it;
            continue;
        }
        sendId(removeCable, it->first);
        it = knownCables.erase(it);
    }
    for (auto it = known.begin(); it != known.end();)
    {
        if (engine->getModule(it->first) == it->second.module)
        {
            ++it;
            continue;
        }
        sendId(removeModule, it->first);
        it = known.erase(it);
    }
    for (const auto id : ids)
        if (known.count(id) == 0)
        {
            auto* const module = engine->getModule(id);
            sendFiles(*module);
            json_t* const moduleJ = engine->moduleToJson(module);
            json_object_set_new(moduleJ, "pos", positionOf(id));
            sendJson(addModule, toText(moduleJ));
            known[id] = stateOf(*module);
        }
    for (const auto id : cableIds)
        if (knownCables.count(id) == 0)
        {
            auto* const cable = engine->getCable(id);
            const auto color = colorOf(id);
            json_t* const cableJ = cable->toJson();
            json_object_set_new(cableJ, "color", json_string(color.c_str()));
            sendJson(addCable, toText(cableJ));
            knownCables[id] = { cable, color };
        }

    auto layout = currentLayout();
    if (!(layout == knownLayout))
    {
        sendLayout(layout);
        knownLayout = std::move(layout);
    }

    std::vector<uint8_t> paramFrame { generation };
    for (auto& [id, state] : known)
    {
        auto& module = *state.module;
        for (size_t i = 0; i < module.params.size(); ++i)
        {
            const float value = module.params[i].getValue();
            if (value == state.params[i])
                continue;
            state.params[i] = value;
            append(paramFrame, ParamRecord { id, uint32_t(i), value });
            moveHostParameter(id, int(i), module.paramQuantities[i]->getScaledValue());
        }
        auto control = controlOf(module);
        if (control != state.control)
        {
            std::vector<uint8_t> frame { generation };
            append(frame, id);
            frame.insert(frame.end(), control.begin(), control.end());
            wclap_dpf::sendToPlugin(racksync::control, frame.data(), frame.size());
            state.control = std::move(control);
        }
    }
    if (paramFrame.size() > 1)
        wclap_dpf::sendToPlugin(params, paramFrame.data(), paramFrame.size());
    if (!gestures.empty() && context->event->draggedWidget == nullptr)
    {
        for (const auto host : gestures)
            context->ui->editParameter(host, false);
        gestures.clear();
    }

    // Module data is JSON: one module a frame
    if (!known.empty())
    {
        next = (next + 1) % known.size();
        auto& [id, state] = *std::next(known.begin(), long(next));
        auto data = dataOf(*engine, *state.module);
        if (data != state.data)
        {
            sendFiles(*state.module);
            sendJson(moduleData, data);
            state.data = std::move(data);
        }
    }
}

void wclap_dpf::receiveFromPlugin(const uint8_t type, const uint8_t* data, const size_t size)
{
    if (context == nullptr || size == 0)
        return;
    contextSet(context);
    DEFER({ contextSet(nullptr); });
    const auto* const end = data + size;
    const uint8_t frameGeneration = *data++;
    auto* const engine = context->engine;

    if (type == racksync::patch || type == file)
    {
        if (frameGeneration != generation || !hasPatch)
        {
            // The first part of a new rack: what the user does to the old one until it is here doesn't count
            generation = frameGeneration;
            hasPatch = false;
        }
    }
    else if (frameGeneration != generation || !hasPatch)
        return;

    switch (type)
    {
        case racksync::patch:
        {
            const auto total = take<uint32_t>(data, end);
            incomingPatch.append(reinterpret_cast<const char*>(data), size_t(end - data));
            if (incomingPatch.size() >= total)
                readPatch();
            break;
        }
        case file:
        {
            int64_t module = -1;
            if (storage.receive(data, size_t(end - data), module))
                newFiles.insert(module);
            break;
        }
        case params:
            while (size_t(end - data) >= sizeof(ParamRecord))
            {
                const auto record = take<ParamRecord>(data, end);
                const auto it = known.find(record.module);
                if (it == known.end() || record.param >= it->second.params.size())
                    continue;
                // Not the knob under the mouse: the user's next move would start from an old value
                auto* const dragged = dynamic_cast<app::ParamWidget*>(context->event->draggedWidget);
                if (dragged != nullptr && dragged->module == it->second.module && dragged->paramId == int(record.param))
                    continue;
                it->second.module->params[record.param].setValue(record.value);
                it->second.params[record.param] = record.value;
            }
            break;
        case moduleData:
            if (json_t* const rootJ = parse(data, size_t(end - data)))
            {
                if (const auto it = known.find(json_integer_value(json_object_get(rootJ, "id"))); it != known.end())
                {
                    applyData(*engine, *it->second.module, rootJ);
                    if (newFiles.erase(it->first) != 0)
                        it->second.module->onAdd(engine::Module::AddEvent());
                    it->second.data = dataOf(*engine, *it->second.module);
                }
                json_decref(rootJ);
            }
            break;
        case lights:
            while (end - data > 10)
            {
                const auto it = known.find(take<int64_t>(data, end));
                const auto count = take<uint16_t>(data, end);
                for (size_t i = 0; i < count; ++i)
                {
                    const auto value = take<uint8_t>(data, end);
                    if (it != known.end() && i < it->second.module->lights.size())
                        it->second.module->lights[i].setBrightness(float(value) / 255.f);
                }
            }
            break;
        case ports:
            while (size_t(end - data) >= sizeof(PortRecord))
            {
                const auto record = take<PortRecord>(data, end);
                engine::Port unused;
                auto* port = &unused;
                if (const auto it = known.find(record.module); it != known.end())
                {
                    auto& module = *it->second.module;
                    if (record.output != 0 && record.port < module.outputs.size())
                        port = &module.outputs[record.port];
                    else if (record.output == 0 && record.port < module.inputs.size())
                        port = &module.inputs[record.port];
                }
                port->channels = std::min(record.channels, uint8_t(PORT_MAX_CHANNELS));
                for (int c = 0; c < record.channels; ++c)
                {
                    const auto voltage = take<float>(data, end);
                    if (c < PORT_MAX_CHANNELS)
                        port->voltages[c] = voltage;
                }
                for (int i = 0; i < 3; ++i)
                    port->plugLights[i].setBrightness(float(record.lights[i]) / 255.f);
            }
            break;
        case display:
            while (end - data > 12)
            {
                const auto it = known.find(take<int64_t>(data, end));
                const auto length = std::min(size_t(take<uint32_t>(data, end)), size_t(end - data));
                if (it != known.end())
                    if (const auto codec = codecs().find(it->second.module->model); codec != codecs().end() && codec->second.display)
                    {
                        Archive archive(data, length);
                        codec->second.display(*it->second.module, archive);
                        it->second.control = controlOf(*it->second.module);
                    }
                data += length;
            }
            break;
        default: break;
    }
}
