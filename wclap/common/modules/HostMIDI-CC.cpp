// HostMIDI-CC with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Cardinal/src/HostMIDI-CC.cpp"
#include "../RackSync.hpp"

// The learn buttons are in the page, the MIDI arrives in the module
static void learning(HostMIDICC& m, racksync::Archive& a) { a(m.midiInput.learningId); }
static racksync::Register<HostMIDICC> sync(modelHostMIDICC, learning, learning);
