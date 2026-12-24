// WTLFO with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/WTLFO.cpp"
#include "../RackSync.hpp"

static racksync::Register<WTLFO> sync(modelLFO2, [](WTLFO& m, racksync::Archive& a) { a(m.lastPos); });
