// The modules of plugins/HetrickCV, see ../plugins.cpp. A file of its own because its names clash with other collections'.
#include "HetrickCV.hpp"

std::vector<Model*> models__HetrickCV()
{
    return {
        modelTwoToFour, modelAnalogToDigital, modelASR, modelBinaryCounter, modelBinaryGate, modelBinaryNoise,
        modelBitshift, modelBlankPanel, modelBoolean3, modelChaos1Op, modelChaos2Op, modelChaos3Op,
        modelChaoticAttractors, modelClockedNoise, modelClockToPhasor, modelComparator, modelContrast, modelCrackle,
        modelDataCompander, modelDelta, modelDigitalToAnalog, modelDust, modelExponent, modelFBSineChaos,
        modelFlipFlop, modelFlipPan, modelGateDelay, modelGateJunction, modelGateJunctionExp, modelGingerbread,
        modelLogicCombine, modelMidSide, modelMinMax, modelNormals, modelPhaseDrivenSequencer,
        modelPhaseDrivenSequencer32, modelPhasorAnalyzer, modelPhasorBurstGen, modelPhasorDivMult,
        modelPhasorEuclidean, modelPhasorFreezer, modelPhasorGates, modelPhasorGates32, modelPhasorGates64,
        modelPhasorGen, modelPhasorGeometry, modelPhasorHumanizer, modelPhasorMixer, modelPhasorOctature,
        modelPhasorProbability, modelPhasorQuadrature, modelPhasorRandom, modelPhasorRanger, modelPhasorReset,
        modelPhasorRhythmGroup, modelPhasorShape, modelPhasorShift, modelPhasorSplitter, modelPhasorStutter,
        modelPhasorSubstepShape, modelPhasorSwing, modelPhasorTimetable, modelPhasorToClock, modelPhasorToRandom,
        modelPhasorToLFO, modelPhasorToWaveforms, modelPolymetricPhasors, modelProbability, modelRandomGates,
        modelRotator, modelRungler, modelScanner, modelTrigShaper, modelVectorMix, modelWaveshape, modelXYToPolar
    };
}
