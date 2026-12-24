// Scope with what its widget shows, see ../RackSync.hpp
#include "../../../plugins/Fundamental/src/Scope.cpp"
#include "../RackSync.hpp"

static racksync::Register<Scope> sync(modelScope, [](Scope& m, racksync::Archive& a)
{
    a(m.channelsX), a(m.channelsY), a(m.bufferIndex);
    const int channelsX = std::min(std::max(m.channelsX, 0), 16), channelsY = std::min(std::max(m.channelsY, 0), 16);
    for (auto& point : m.pointBuffer)
    {
        for (int c = 0; c < channelsX; ++c)
            a(point.minX[c]), a(point.maxX[c]);
        for (int c = 0; c < channelsY; ++c)
            a(point.minY[c]), a(point.maxY[c]);
    }
});
