// The modules of plugins/nonlinearcircuits, see ../plugins.cpp. A file of its own because its names clash with other collections'.
#include "NLC.hpp"

std::vector<Model*> models__nonlinearcircuits()
{
    return {
        model4Seq, modelCipher, modelBOOLs, modelDivideConquer, modelDivineCMOS, modelDoubleNeuron, modelGenie,
        modelLetsSplosh, modelNeuron, modelNumberwang, modelRouter, modelSegue, modelSlothApathy, modelSlothInertia,
        modelSlothTorpor, modelSplish, modelSquidAxon, modelStatues, modelTripleSloth
    };
}
