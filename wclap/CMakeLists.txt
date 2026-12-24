# Cardinal Synth as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations.
# Run fetch-deps.sh once before. NOTES.md says what is in and what isn't.
cmake_minimum_required(VERSION 3.25)
project(cardinal-wclap VERSION 0.26.2 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(HERE "${CMAKE_CURRENT_LIST_DIR}")
get_filename_component(ROOT "${HERE}/.." ABSOLUTE)
set(CIRCUIT_FORGE_DPF "${ROOT}/dpf")
include("${CIRCUIT_FORGE}/cmake/circuit-forge-dpf.cmake")

set(BUNDLE "${CMAKE_BINARY_DIR}/cardinal.wclap")
set(SRC "${ROOT}/src")
set(RACK "${SRC}/Rack")
set(DEPS "${HERE}/deps")
set(PLUGINS "${ROOT}/plugins")

# ---------------------------------------------------------------------------------------------------------------------
# Libraries, in the versions of src/Rack/dep/Makefile

file(GLOB ZSTD "${DEPS}/zstd/lib/common/*.c" "${DEPS}/zstd/lib/compress/*.c" "${DEPS}/zstd/lib/decompress/*.c")
file(GLOB JANSSON "${DEPS}/jansson/src/*.c")
add_library(cardinal_deps STATIC ${ZSTD} ${JANSSON}
    "${RACK}/dep/speexdsp/libspeexdsp/resample.c"
    "${DEPS}/libsamplerate/src/samplerate.c" "${DEPS}/libsamplerate/src/src_linear.c"
    "${DEPS}/libsamplerate/src/src_sinc.c" "${DEPS}/libsamplerate/src/src_zoh.c"
    "${RACK}/dep/pffft/pffft.c" "${RACK}/dep/pffft/fftpack.c" "${RACK}/dep/tinyexpr/tinyexpr.c")
target_include_directories(cardinal_deps PUBLIC "${HERE}/libs" "${DEPS}/jansson/src" "${DEPS}/zstd/lib" "${DEPS}/zstd/lib/common"
    "${RACK}/dep/speexdsp/include" "${DEPS}/libsamplerate/src")
target_compile_definitions(cardinal_deps PRIVATE HAVE_CONFIG_H HAVE_STDINT_H
    PFFFT_SIMD_DISABLE TE_POW_FROM_RIGHT TE_NAT_LOG)
target_compile_options(cardinal_deps PRIVATE -w -ffunction-sections -fdata-sections ${CIRCUIT_FORGE_COMPILE_OPTIONS})

# ---------------------------------------------------------------------------------------------------------------------
# Rack, Cardinal and the module collections: src/Makefile, src/Makefile.cardinal.mk and plugins/Makefile

file(GLOB RACK_SOURCES "${RACK}/src/*.c*" "${RACK}/src/*/*.c*")
list(FILTER RACK_SOURCES EXCLUDE REGEX "/src/(asset|audio|common|context|dep|discord|gamepad|keyboard|library|midi|midiloopback|network|patch|plugin|rtaudio|rtmidi|system)\\.cpp$")
list(FILTER RACK_SOURCES EXCLUDE REGEX "/src/(core/.*|app/(AudioDisplay|Browser|MenuBar|MidiDisplay|ModuleWidget|Scene|TipWindow)|dsp/minblep|engine/Engine|plugin/Model|widget/OpenGlWidget|window/Window)\\.cpp$")
list(APPEND RACK_SOURCES
    "${SRC}/AsyncDialog.cpp" "${SRC}/CardinalCommon.cpp" "${SRC}/CardinalRemote.cpp" "${SRC}/CardinalModuleWidget.cpp"
    "${SRC}/custom/Browser.cpp" "${SRC}/custom/asset.cpp" "${SRC}/custom/dep.cpp" "${SRC}/custom/library.cpp"
    "${SRC}/custom/network.cpp" "${SRC}/custom/osdialog.cpp"
    "${SRC}/override/blendish.c" "${SRC}/override/common.cpp" "${SRC}/override/context.cpp" "${SRC}/override/minblep.cpp"
    "${SRC}/override/plugin.cpp" "${SRC}/override/Engine.cpp" "${SRC}/override/Model.cpp" "${SRC}/override/ModuleWidget.cpp"
    "${SRC}/override/OpenGlWidget.cpp" "${SRC}/override/Scene.cpp" "${RACK}/dep/osdialog/osdialog.c"
    "${HERE}/common/system.cpp" "${HERE}/common/plugins.cpp" "${HERE}/common/RackSync.cpp")

# Modules whose widgets show more than parameters and lights are compiled through common/modules
set(WITH_DISPLAY ADSR HostAudio HostMIDI-CC HostMIDI-Gate HostMIDI-Map HostTime Merge Octave Quantizer Scope Sum VCA-1 WTLFO WTVCO)
set(CARDINAL_MODULES Blank HostAudio HostCV HostMIDI HostMIDI-CC HostMIDI-Gate
    HostMIDI-Map HostParameters HostParameters-Map HostTime TextEditor)
file(GLOB FUNDAMENTAL_MODULES RELATIVE "${PLUGINS}/Fundamental/src" "${PLUGINS}/Fundamental/src/*.cpp")
list(TRANSFORM FUNDAMENTAL_MODULES REPLACE "\\.cpp$" "")
list(REMOVE_ITEM FUNDAMENTAL_MODULES plugin)

function(collection name)
    foreach(module ${ARGN})
        if(IS_ABSOLUTE "${module}")
            set(source "${module}")
        elseif("${name}/${module}" MATCHES "^(Cardinal|Fundamental)/" AND module IN_LIST WITH_DISPLAY)
            set(source "${HERE}/common/modules/${module}.cpp")
        else()
            set(source "${PLUGINS}/${name}/src/${module}.cpp")
        endif()
        set_source_files_properties("${source}" PROPERTIES
            COMPILE_DEFINITIONS "pluginInstance=pluginInstance__${name};${${name}_DEFINITIONS}"
            INCLUDE_DIRECTORIES "${PLUGINS}/${name}/src;${${name}_INCLUDES}")
        list(APPEND MODULE_SOURCES "${source}")
    endforeach()
    set(MODULE_SOURCES "${MODULE_SOURCES}" PARENT_SCOPE)
endfunction()
collection(Cardinal ${CARDINAL_MODULES})
collection(Fundamental ${FUNDAMENTAL_MODULES})

# These show parameters and lights only. Same files, definitions and names as in plugins/Makefile
set(HetrickCV_INCLUDES "${PLUGINS}/HetrickCV/Gamma")
set(HetrickCV_DEFINITIONS _WASI_EMULATED_SIGNAL) # Gamma's pstdint.h includes signal.h without using it
foreach(symbol ASR BlankPanel FlipFlop MidSide MinMax PanelBaseWidget InverterWidget)
    list(APPEND HetrickCV_DEFINITIONS "${symbol}=HetrickCV${symbol}" "model${symbol}=modelHetrickCV${symbol}"
        "${symbol}Widget=HetrickCV${symbol}Widget")
endforeach()
file(GLOB HETRICKCV_FILES "${PLUGINS}/HetrickCV/src/*.cpp" "${PLUGINS}/HetrickCV/src/DSP/*.cpp"
    "${PLUGINS}/HetrickCV/src/DSP/Phasors/*.cpp")
list(FILTER HETRICKCV_FILES EXCLUDE REGEX "/HetrickCV\\.cpp$")
collection(HetrickCV ${HETRICKCV_FILES} "${PLUGINS}/HetrickCV/Gamma/src/arr.cpp" "${PLUGINS}/HetrickCV/Gamma/src/Domain.cpp"
    "${PLUGINS}/HetrickCV/Gamma/src/scl.cpp" "${HERE}/common/collections/HetrickCV.cpp")
file(GLOB NLC_FILES "${PLUGINS}/nonlinearcircuits/src/*.cpp")
list(FILTER NLC_FILES EXCLUDE REGEX "/NLC\\.cpp$")
collection(nonlinearcircuits ${NLC_FILES} "${HERE}/common/collections/nonlinearcircuits.cpp")
set(COLLECTIONS Cardinal Fundamental HetrickCV nonlinearcircuits)

set(DRWAV "${PLUGINS}/Fundamental/src/dr_wav.c")

add_library(cardinal_flags INTERFACE)
target_include_directories(cardinal_flags INTERFACE "${ROOT}/include" "${ROOT}/include/simd-compat" "${ROOT}/include/linux-compat"
    "${ROOT}/dep/include" "${SRC}" "${RACK}/include" "${RACK}/include/dsp" "${RACK}/dep/filesystem/include"
    "${RACK}/dep/fuzzysearchdatabase/src" "${RACK}/dep/glfw/include" "${RACK}/dep/nanosvg/src" "${RACK}/dep/oui-blendish"
    "${RACK}/dep/pffft" "${RACK}/dep/tinyexpr" "${RACK}/dep/simde" "${RACK}/dep/osdialog" "${CIRCUIT_FORGE_DPF}/dgl/src/nanovg"
    "${CIRCUIT_FORGE_DPF}/distrho" "${HERE}" "${PLUGINS}")
target_compile_definitions(cardinal_flags INTERFACE
    CARDINAL_WCLAP CARDINAL_PLUGIN_PREFIX="" DISTRHO_NAMESPACE=CardinalDISTRHO DGL_NAMESPACE=CardinalDGL NVG_DISABLE_SKIPPING_WHITESPACE
    NVG_FONT_TEXTURE_FLAGS=NVG_IMAGE_NEAREST DGL_USE_NANOVG_FBO DGL_USE_FILE_BROWSER
    USING_CARDINAL_NOT_RACK ARCH_LIN NANOVG_GLES2_FORCED PRIVATE= nsvgDelete=nsvgDeleteCardinal
    nsvgParseFromFile=nsvgParseFromFileCardinal SIMDE_WASM_SIMD128_NATIVE SIMDE_ACCURACY_PREFERENCE=0
    SIMDE_FAST_CONVERSION_RANGE SIMDE_FAST_MATH SIMDE_FAST_NANS SIMDE_FAST_ROUND_MODE SIMDE_FAST_ROUND_TIES
    WCLAP_DPF_VERSION="${PROJECT_VERSION}" WCLAP_DPF_DESCRIPTION="Virtual modular synthesizer, VCV Rack as a plugin")
target_compile_options(cardinal_flags INTERFACE -w -fno-strict-aliasing -ffunction-sections -fdata-sections)
target_link_libraries(cardinal_flags INTERFACE cardinal_deps)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    add_executable(cardinal_editor ${RACK_SOURCES} ${MODULE_SOURCES} "${DRWAV}" "${RACK}/src/patch.cpp"
        "${SRC}/CardinalUI.cpp" "${SRC}/custom/glfw.cpp" "${SRC}/override/MenuBar.cpp" "${SRC}/override/Window.cpp"
        "${PLUGINS}/Cardinal/src/ImGuiWidget.cpp" "${PLUGINS}/Cardinal/src/ImGuiTextEditor.cpp"
        "${PLUGINS}/Cardinal/src/DearImGui.cpp" "${PLUGINS}/Cardinal/src/DearImGuiColorTextEditor.cpp"
        editor/RackSync.cpp)
    target_compile_definitions(cardinal_editor PRIVATE CARDINAL_COMMON_UI_ONLY)
    target_link_libraries(cardinal_editor PRIVATE cardinal_flags)
    circuit_forge_dpf_editor(cardinal_editor BUNDLE "${BUNDLE}" INFO "${HERE}" PAGE "${HERE}/index.html")
    include(resources.cmake)
else()
    add_executable(cardinal_module ${RACK_SOURCES} ${MODULE_SOURCES} "${DRWAV}"
        "${SRC}/CardinalPlugin.cpp" "${SRC}/custom/RemoteNanoVG.cpp" "${SRC}/custom/RemoteWindow.cpp"
        dsp/patch.cpp dsp/RackSync.cpp)
    target_compile_definitions(cardinal_module PRIVATE HEADLESS)
    target_link_libraries(cardinal_module PRIVATE cardinal_flags)
    circuit_forge_dpf_module(cardinal_module BUNDLE "${BUNDLE}" INFO "${HERE}")
    # The licences of everything in the bundle. Three libraries have theirs in a source file only
    foreach(licence "Cardinal=${ROOT}/LICENSE" "Cardinal-components=${ROOT}/docs/LICENSES.md" "DPF=${CIRCUIT_FORGE_DPF}/LICENSE"
        "pugl=${CIRCUIT_FORGE_DPF}/dgl/src/pugl-upstream/COPYING" "NanoVG=${CIRCUIT_FORGE_DPF}/dgl/src/nanovg/LICENSE.txt"
        "Rack=${RACK}/LICENSE.md" "Rack-libraries=${RACK}/LICENSE-dist.md" "filesystem=${RACK}/dep/filesystem/LICENSE"
        "NanoSVG=${RACK}/dep/nanosvg/LICENSE.txt" "osdialog=${RACK}/dep/osdialog/LICENSE.txt"
        "blendish=${RACK}/dep/oui-blendish/LICENSE" "simde=${RACK}/dep/simde/COPYING" "speexdsp=${RACK}/dep/speexdsp/COPYING"
        "tinyexpr=${RACK}/dep/tinyexpr/LICENSE" "pffft=${RACK}/dep/pffft/pffft.h"
        "FuzzySearchDatabase=${RACK}/dep/fuzzysearchdatabase/src/FuzzySearchDatabase.hpp"
        "jansson=${HERE}/deps/jansson/LICENSE" "zstd=${HERE}/deps/zstd/LICENSE" "libsamplerate=${HERE}/deps/libsamplerate/COPYING"
        "DearImGui=${PLUGINS}/Cardinal/src/DearImGui/LICENSE.txt"
        "ImGuiColorTextEdit=${PLUGINS}/Cardinal/src/DearImGuiColorTextEditor/LICENSE"
        "Fundamental=${PLUGINS}/Fundamental/LICENSE" "HetrickCV=${PLUGINS}/HetrickCV/LICENSE.txt"
        "Gamma=${PLUGINS}/HetrickCV/Gamma/LICENSE" "nonlinearcircuits=${PLUGINS}/nonlinearcircuits/LICENSE.txt")
        string(REGEX MATCH "^([^=]+)=(.+)$" _ "${licence}")
        configure_file("${CMAKE_MATCH_2}" "${BUNDLE}/licenses/${CMAKE_MATCH_1}.txt" COPYONLY)
    endforeach()
    foreach(name ${COLLECTIONS})
        configure_file("${PLUGINS}/${name}/plugin.json" "${CMAKE_BINARY_DIR}/files/PluginManifests/${name}.json" COPYONLY)
        list(APPEND MANIFESTS "${CMAKE_BINARY_DIR}/files/PluginManifests/${name}.json")
    endforeach()
    configure_file(synth.vcv "${CMAKE_BINARY_DIR}/files/patches/templates/synth.vcv" COPYONLY)
    circuit_forge_memfs(cardinal_module ROOT /resources BASE "${CMAKE_BINARY_DIR}/files" FILES
        ${MANIFESTS} "${CMAKE_BINARY_DIR}/files/patches/templates/synth.vcv")
endif()
