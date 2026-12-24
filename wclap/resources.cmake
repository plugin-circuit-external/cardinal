# The files of the page, at /resources: panels, fonts, presets, manifests, the default patch. Only what may be passed on:
# Rack's ComponentLibrary (CC-BY-NC) is replaced by components.py, Cardinal's Miku artwork (CC-BY-NC) is left out.
set(FILES "${CMAKE_BINARY_DIR}/files")
file(REMOVE_RECURSE "${FILES}")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND "${Python3_EXECUTABLE}" "${HERE}/components.py" "${FILES}/ComponentLibrary" COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${HERE}/components.py" "${HERE}/synth.vcv")

file(COPY "${RACK}/res/fonts" DESTINATION "${FILES}")
foreach(name ${COLLECTIONS})
    # SVG only: HetrickCV has a commercial font (Effra) and sources of its drawings there
    file(COPY "${PLUGINS}/${name}/res" DESTINATION "${FILES}/${name}" FILES_MATCHING PATTERN "*.svg" PATTERN "Miku" EXCLUDE
        PATTERN "AIDA-X.svg" EXCLUDE PATTERN "aida-x*" EXCLUDE PATTERN "illustrator*" EXCLUDE PATTERN "affinity*" EXCLUDE
        PATTERN "Fonts" EXCLUDE PATTERN "Logos" EXCLUDE)
    if(IS_DIRECTORY "${PLUGINS}/${name}/presets")
        file(COPY "${PLUGINS}/${name}/presets" DESTINATION "${FILES}/${name}")
    endif()
    configure_file("${PLUGINS}/${name}/plugin.json" "${FILES}/PluginManifests/${name}.json" COPYONLY)
endforeach()
configure_file(synth.vcv "${FILES}/patches/templates/synth.vcv" COPYONLY)
target_link_options(cardinal_editor PRIVATE "SHELL:--preload-file \"${FILES}@/resources\"")
