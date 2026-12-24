// ADSR with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/ADSR.cpp"
#include "../RackSync.hpp"

static racksync::Register<ADSR> sync(modelADSR, [](ADSR& m, racksync::Archive& a)
{
    a(m.attackLambda[0]), a(m.decayLambda[0]), a(m.releaseLambda[0]), a(m.sustain[0]);
});
