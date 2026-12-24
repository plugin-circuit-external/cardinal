// HostTime with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Cardinal/src/HostTime.cpp"
#include "../RackSync.hpp"

static racksync::Register<HostTime> sync(modelHostTime, [](HostTime& m, racksync::Archive& a) { a(m.timeInfo); });
