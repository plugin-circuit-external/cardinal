// Octave with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/Octave.cpp"
#include "../RackSync.hpp"

static racksync::Register<Octave> sync(modelOctave, [](Octave& m, racksync::Archive& a) { a(m.lastOctave); });
