// HostMIDI-Gate with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Cardinal/src/HostMIDI-Gate.cpp"
#include "../RackSync.hpp"

// The learn buttons are in the page, the MIDI arrives in the module
static void learning(HostMIDIGate& m, racksync::Archive& a) { a(m.midiInput.learningId); }
static racksync::Register<HostMIDIGate> sync(modelHostMIDIGate, learning, learning);
