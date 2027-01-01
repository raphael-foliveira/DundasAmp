#pragma once
#include "Params.h"
namespace dundasamp {
constexpr int presetIds[]={
    voice,inputTrim,drive,bass,middle,treble,outputTrim,
    abLow,abHigh,bcLow,bcHigh,cdLow,cdHigh,presence,abGain,bcGain,cdGain,inputLow,inputHigh,
    inputLowSlope,inputHighSlope,abLowSlope,abHighSlope,bcLowSlope,bcHighSlope,cdLowSlope,cdHighSlope,
    master,sag,depth,biasA,biasB,biasC,biasD,powerBias,midNetwork,negativeFeedback,presenceFreq,depthFreq,slopeR,trebleCap
};
struct FactoryPreset {
    const wchar_t* name;
    const wchar_t* label;
    std::array<double,sizeof(presetIds)/sizeof(*presetIds)> data;
    template<class Set> void recall(Set set) const {
        for(size_t i=0;i<data.size();i++){
            int id=presetIds[i];
            set(id,specs[id].norm(data[i]));
        }
    }
    bool matches(const Values& v) const {
        for(size_t i=0;i<data.size();i++){
            int id=presetIds[i];
            if(std::abs(v[id]-specs[id].norm(data[i]))>1.e-6)return false;
        }
        return true;
    }
};
inline constexpr std::array<FactoryPreset,8> factoryPresets={{
#include "PresetData.inc"
}};
}
