// WTVCO with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/WTVCO.cpp"
#include "../RackSync.hpp"

static racksync::Register<WTVCO> sync(modelVCO2, [](WTVCO& m, racksync::Archive& a) { a(m.lastPos); });
