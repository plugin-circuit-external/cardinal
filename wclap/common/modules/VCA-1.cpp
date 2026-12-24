// VCA-1 with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/VCA-1.cpp"
#include "../RackSync.hpp"

static racksync::Register<VCA_1> sync(modelVCA_1, [](VCA_1& m, racksync::Archive& a)
{
    a(m.lastChannels), a(m.lastGains);
});
