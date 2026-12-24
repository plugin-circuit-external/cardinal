// Sum with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/Sum.cpp"
#include "../RackSync.hpp"

static racksync::Register<Sum> sync(modelSum, [](Sum& m, racksync::Archive& a)
{
    a(m.levelMeter), a(m.lastChannels);
    m.resetMeters = !a.isReading(); // as in HostAudio.cpp
});
