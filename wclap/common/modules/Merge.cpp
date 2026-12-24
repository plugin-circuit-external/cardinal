// Merge with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/Merge.cpp"
#include "../RackSync.hpp"

static racksync::Register<Merge> sync(modelMerge, [](Merge& m, racksync::Archive& a) { a(m.automaticChannels); });
