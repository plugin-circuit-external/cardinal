// Quantizer with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/Quantizer.cpp"
#include "../RackSync.hpp"

static racksync::Register<Quantizer> sync(modelQuantizer, [](Quantizer& m, racksync::Archive& a) { a(m.playingNotes); });
