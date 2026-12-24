// The module's patch manager. Without a scene nobody else remembers where the modules are and which colour a cable has,
// so this one keeps the layout: from the patch it loads, then as the page changes it.
#pragma once

#include <patch.hpp>

#include <jansson.h>

#include <map>
#include <string>

struct DspPatch : rack::patch::Manager
{
    struct Layout
    {
        std::map<int64_t, std::pair<double, double>> modules; // in grid units
        std::map<int64_t, std::string> cables;                // colours
        double zoom = 1.0, gridOffset[2] = {};
    } layout;

    void readLayout(json_t* rootJ);
    void writeLayout(json_t* rootJ) const;

    /** Counts whole patches: a page's edit of an older one is void. */
    uint8_t generation = 0;
};
