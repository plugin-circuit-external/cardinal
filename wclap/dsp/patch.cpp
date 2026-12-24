// Rack's src/patch.cpp for a rack without a scene: the same files and JSON, no dialogs.
#include "DspPatch.hpp"

#include <asset.hpp>
#include <context.hpp>
#include <engine/Engine.hpp>
#include <engine/ParamHandle.hpp>
#include <history.hpp>
#include <settings.hpp>
#include <string.hpp>
#include <system.hpp>

#include "../../src/CardinalCommon.hpp"
#include "plugincontext.hpp"

#include <cstring>

using rack::Exception;

void DspPatch::readLayout(json_t* const rootJ)
{
    size_t i;
    json_t* itemJ;
    json_array_foreach(json_object_get(rootJ, "modules"), i, itemJ)
    {
        json_t* const idJ = json_object_get(itemJ, "id");
        double x = 0.0, y = 0.0;
        if (json_unpack(json_object_get(itemJ, "pos"), "[F, F]", &x, &y) == 0)
            layout.modules[idJ != nullptr ? json_integer_value(idJ) : int64_t(i)] = { x, y };
    }
    json_t* const cablesJ = json_object_get(rootJ, "cables");
    json_array_foreach(cablesJ != nullptr ? cablesJ : json_object_get(rootJ, "wires"), i, itemJ)
    {
        json_t* const idJ = json_object_get(itemJ, "id");
        if (const char* const color = json_string_value(json_object_get(itemJ, "color")))
            layout.cables[idJ != nullptr ? json_integer_value(idJ) : int64_t(i)] = color;
    }
    if (json_t* const zoomJ = json_object_get(rootJ, "zoom"))
        layout.zoom = json_number_value(zoomJ);
    json_unpack(json_object_get(rootJ, "gridOffset"), "[F, F]", &layout.gridOffset[0], &layout.gridOffset[1]);
}

void DspPatch::writeLayout(json_t* const rootJ) const
{
    json_object_set_new(rootJ, "zoom", json_real(layout.zoom));
    json_object_set_new(rootJ, "gridOffset", json_pack("[f, f]", layout.gridOffset[0], layout.gridOffset[1]));

    size_t i;
    json_t* itemJ;
    json_array_foreach(json_object_get(rootJ, "modules"), i, itemJ)
    {
        const auto it = layout.modules.find(json_integer_value(json_object_get(itemJ, "id")));
        const auto pos = it != layout.modules.end() ? it->second : std::pair<double, double>();
        json_object_set_new(itemJ, "pos", json_pack("[i, i]", int(std::lround(pos.first)), int(std::lround(pos.second))));
    }
    json_array_foreach(json_object_get(rootJ, "cables"), i, itemJ)
    {
        const auto it = layout.cables.find(json_integer_value(json_object_get(itemJ, "id")));
        if (it != layout.cables.end())
            json_object_set_new(itemJ, "color", json_string(it->second.c_str()));
    }
}

rack::patch::Manager* newWclapPatchManager() { return new DspPatch; }

/** Host parameters start with the values of the knobs that the template maps them to: otherwise the host shows 0 for
    all of them, and the first automation of a parameter would start there. */
void wclapReadMappedParameters(CardinalPluginContext* const context)
{
    for (const auto id : context->engine->getModuleIds())
    {
        auto* const module = context->engine->getModule(id);
        if (module->model->slug != "HostParametersMap")
            continue;
        json_t* const moduleJ = context->engine->moduleToJson(module);
        size_t i;
        json_t* mapJ;
        json_array_foreach(json_object_get(json_object_get(moduleJ, "data"), "maps"), i, mapJ)
        {
            const auto host = json_integer_value(json_object_get(mapJ, "hostParamId"));
            auto* const target = context->engine->getModule(json_integer_value(json_object_get(mapJ, "moduleId")));
            const auto param = json_integer_value(json_object_get(mapJ, "paramId"));
            if (host < 0 || host >= kModuleParameterCount || target == nullptr || param < 0 || size_t(param) >= target->params.size())
                continue;
            const float scaled = target->paramQuantities[size_t(param)]->getScaledValue();
            context->parameters[host] = 10.f * (json_is_true(json_object_get(mapJ, "inverted")) ? 1.f - scaled : scaled);
        }
        json_decref(moduleJ);
    }
}

namespace rack::patch
{
Manager::Manager() {}
Manager::~Manager() {}

void Manager::clear()
{
    path = "";
    if (APP->history)
        APP->history->clear();

    // One by one, as the scene's widgets do it: Engine::clear() deletes modules inside its lock, and some take it again
    auto* const engine = APP->engine;
    for (const auto id : engine->getCableIds())
    {
        auto* const cable = engine->getCable(id);
        engine->removeCable(cable);
        delete cable;
    }
    for (const auto id : engine->getModuleIds())
    {
        auto* const module = engine->getModule(id);
        engine->removeModule(module);
        delete module;
    }
    static_cast<DspPatch*>(this)->layout = {};
}

void Manager::saveAutosave()
{
    json_t* const rootJ = toJson();
    system::createDirectories(autosavePath);
    if (FILE* const file = std::fopen(system::join(autosavePath, "patch.json").c_str(), "w"))
    {
        json_dumpf(rootJ, file, JSON_INDENT(2));
        std::fclose(file);
    }
    json_decref(rootJ);
}

void Manager::clearAutosave() { system::removeRecursively(autosavePath); }

void Manager::cleanAutosave()
{
    const auto modulesDir = system::join(autosavePath, "modules");
    for (const auto& entry : system::getEntries(modulesDir))
        if (APP->engine->getModule(std::strtoll(system::getFilename(entry).c_str(), nullptr, 10)) == nullptr)
            system::removeRecursively(entry);
}

void Manager::load(std::string path)
{
    clear();
    clearAutosave();
    system::createDirectories(autosavePath);

    // .vcv files are plain JSON (before Rack 2) or a .tar.zst archive
    const auto data = system::readFile(path);
    if (data.size() >= 4 && std::memcmp(data.data(), "\x28\xb5\x2f\xfd", 4) == 0)
        system::unarchiveToDirectory(data, autosavePath);
    else
        system::writeFile(system::join(autosavePath, "patch.json"), data);
    loadAutosave();
}

void Manager::loadTemplate()
{
    try
    {
        load(factoryTemplatePath);
    }
    catch (const std::exception& e)
    {
        WARN("Could not load the template patch: %s", e.what());
        clear();
        clearAutosave();
    }
    path = "";
    APP->history->setSaved();
}

void Manager::loadAutosave()
{
    const auto data = system::readFile(system::join(autosavePath, "patch.json"));
    json_error_t error;
    json_t* const rootJ = json_loadb(reinterpret_cast<const char*>(data.data()), data.size(), 0, &error);
    if (rootJ == nullptr)
        throw Exception("Failed to load patch. JSON parsing error at %d:%d %s", error.line, error.column, error.text);
    DEFER({ json_decref(rootJ); });
    fromJson(rootJ);
}

json_t* Manager::toJson()
{
    json_t* const rootJ = json_object();
    json_object_set_new(rootJ, "version", json_string(APP_VERSION.c_str()));
    if (!path.empty())
        json_object_set_new(rootJ, "path", json_string(path.c_str()));
    if (!APP->history->isSaved())
        json_object_set_new(rootJ, "unsaved", json_true());
    json_t* const engineJ = APP->engine->toJson();
    json_object_update(rootJ, engineJ);
    json_decref(engineJ);
    static_cast<const DspPatch*>(this)->writeLayout(rootJ);
    return rootJ;
}

void Manager::fromJson(json_t* const rootJ)
{
    clear();
    warningLog = "";
    if (const char* const saved = json_string_value(json_object_get(rootJ, "path")))
        path = saved;
    if (json_object_get(rootJ, "unsaved") == nullptr)
        APP->history->setSaved();
    static_cast<DspPatch*>(this)->readLayout(rootJ);
    APP->engine->fromJson(rootJ);
}

void Manager::log(std::string msg) { warningLog += msg + "\n"; }
} // namespace rack::patch
