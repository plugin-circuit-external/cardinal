// HostMIDI-Map with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Cardinal/src/HostMIDI-Map.cpp"
#include "../RackSync.hpp"

// The learn buttons are in the page, the MIDI arrives in the module
static void learning(HostMIDIMap& m, racksync::Archive& a) { a(m.learningId); }
static racksync::Register<HostMIDIMap> sync(modelHostMIDIMap, learning, learning);
