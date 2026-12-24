// HostAudio with its level meter, see ../RackSync.hpp. The module leaves the meter out when there is no window
// (HEADLESS), but here the window is in the page: the widgets that come with it are dropped by helpers.hpp.
#include "../../../plugins/Cardinal/src/plugin.hpp"
#include "plugincontext.hpp"
#undef HEADLESS
#include "../../../plugins/Cardinal/src/HostAudio.cpp"
#include "../RackSync.hpp"

static racksync::Register<HostAudio2> sync(modelHostAudio2, [](HostAudio2& m, racksync::Archive& a)
{
    a(m.gainMeterL), a(m.gainMeterR);
    m.resetMeters = !a.isReading(); // true: the next buffer starts a new maximum. false: the widget has a new value
});
