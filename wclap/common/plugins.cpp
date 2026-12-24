// The module collections in this build, in place of plugins/plugins.cpp (whose StaticPluginLoader this follows).
#include "Cardinal/src/plugin.hpp"
#include "Fundamental/src/plugin.hpp"

#include "DistrhoUtils.hpp"

#include <asset.hpp>
#include <plugin.hpp>
#include <string.hpp>

std::vector<Model*> hostTerminalModels;
Plugin* pluginInstance__Cardinal;
Plugin* pluginInstance__Fundamental;
Plugin* pluginInstance__HetrickCV;
Plugin* pluginInstance__nonlinearcircuits;
std::vector<Model*> models__HetrickCV();
std::vector<Model*> models__nonlinearcircuits();

namespace rack
{
namespace asset
{
std::string pluginManifest(const std::string& dirname);
std::string pluginPath(const std::string& dirname);
}

namespace plugin
{
/** Loads the manifest of a collection and registers those of its modules that are built. */
static void load(Plugin*& instance, const char* name, const std::vector<Model*>& models)
{
    auto* const p = instance = new Plugin;
    p->path = asset::pluginPath(name);

    json_error_t error;
    json_t* const rootJ = json_load_file(asset::pluginManifest(name).c_str(), 0, &error);
    if (rootJ == nullptr)
    {
        d_stderr2("%s: no manifest: %s", name, error.text);
        return;
    }

    // The major version is Rack's: everything here is compiled against this one
    const char* const version = json_string_value(json_object_get(rootJ, "version"));
    if (version == nullptr || !string::startsWith(version, APP_VERSION_MAJOR + "."))
        json_object_set_new(rootJ, "version", json_string((APP_VERSION_MAJOR + ".0").c_str()));
    p->fromJson(rootJ);
    for (auto* model : models)
        p->addModel(model);

    // Modules that aren't in this build
    json_t* const modulesJ = json_object_get(rootJ, "modules");
    for (size_t i = json_array_size(modulesJ); i-- > 0;)
    {
        const char* const slug = json_string_value(json_object_get(json_array_get(modulesJ, i), "slug"));
        if (slug == nullptr || p->getModel(slug) == nullptr)
            json_array_remove(modulesJ, i);
    }
    p->modulesFromJson(modulesJ);
    json_decref(rootJ);
    plugins.push_back(p);
}

void initStaticPlugins()
{
    load(pluginInstance__Cardinal, "Cardinal",
         { modelCardinalBlank, modelHostAudio2, modelHostAudio8, modelHostCV,
           modelHostMIDI, modelHostMIDICC, modelHostMIDIGate, modelHostMIDIMap, modelHostParameters, modelHostParametersMap,
           modelHostTime, modelTextEditor });
    hostTerminalModels = { modelHostAudio2, modelHostAudio8, modelHostCV, modelHostMIDI, modelHostMIDICC, modelHostMIDIGate,
                           modelHostMIDIMap, modelHostParameters, modelHostParametersMap, modelHostTime };

    load(pluginInstance__Fundamental, "Fundamental",
         { model_8vert, modelADSR, modelDelay, modelLFO, modelLFO2, modelMerge, modelMidSide, modelMixer, modelMutes, modelNoise,
           modelOctave, modelPulses, modelQuantizer, modelRandom, modelScope, modelSEQ3, modelSequentialSwitch1,
           modelSequentialSwitch2, modelSplit, modelSum, modelVCA, modelVCA_1, modelVCF, modelVCMixer, modelVCO, modelVCO2 });
    load(pluginInstance__HetrickCV, "HetrickCV", models__HetrickCV());
    load(pluginInstance__nonlinearcircuits, "nonlinearcircuits", models__nonlinearcircuits());
}

void destroyStaticPlugins()
{
    for (auto* p : plugins)
        delete p;
    plugins.clear();
}

void updateStaticPluginsDarkMode() {}
} // namespace plugin
} // namespace rack
