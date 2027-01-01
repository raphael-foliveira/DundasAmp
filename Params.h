#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <string>
#include <vector>

namespace dundasamp {
// Append only. Preset files and DAW automation use these IDs.
enum Id {
    voice, inputTrim, drive, bass, middle, treble, outputTrim, irOn,
    abLow, abHigh, bcLow, bcHigh, cdLow, cdHigh, bypass, presence,
    abGain, bcGain, cdGain, inputLow, inputHigh,
    inputLowSlope, inputHighSlope, abLowSlope, abHighSlope,
    bcLowSlope, bcHighSlope, cdLowSlope, cdHighSlope,
    pedalOn, pedalBass, pedalMid, pedalFreq, pedalTop, pedalDrive, pedalLevel,
    eqBypass, abEqBypass, bcEqBypass, cdEqBypass, bandStart, master=bandStart+24*6, sag, depth,
    biasA, biasB, biasC, biasD, powerBias,
    midNetwork, postBypass, postBandStart, negativeFeedback=postBandStart+36,
    presenceFreq, depthFreq, slopeR, trebleCap, parameterCount
};
using Values = std::array<double,parameterCount>;
struct Spec {
    std::string title, unit;
    double low, high, initial;
    std::vector<std::string> options{};
    int steps() const {return options.empty()?0:int(options.size())-1;}
    double plain(double n) const {return low+n*(high-low);}
    double norm(double x) const {return std::clamp((x-low)/(high-low),0.,1.);}
};
inline Spec slopeSpec(const char* title){return {title,"",0,1,0,{"6 dB/oct","12 dB/oct"}};}
// Same slot order and placement as DundaStrip Graphic.
enum EQField { bandOn, bandKind, bandHz, bandDb, bandQ, bandSlope };
enum BandShape { Bell, HighPass, LowShelf, LowPass, HighShelf };
constexpr double smoothQ=.7071067811865475244;
constexpr int postStage=4;
constexpr int eqSwitch(int stage){return stage==postStage?postBypass:eqBypass+stage;}
constexpr int slot(int stage,int band){return (stage==postStage?postBandStart:bandStart+36*stage)+6*band;}
constexpr int eqField(int id){
    return id>=postBandStart && id<negativeFeedback?(id-postBandStart)%6:
           id>=bandStart && id<master?(id-bandStart)%6:-1;
}
constexpr int cutId(int stage,int side){return (stage?abLow+2*(stage-1):inputLow)+side;}
constexpr bool isPass(int type){return type==HighPass || type==LowPass;}
constexpr double initialQ(int type){return type==Bell?1.:smoothQ;}
constexpr int placement(double f,bool below){
    return f<100?(below?HighPass:LowShelf):f>10000?(below?LowPass:HighShelf):Bell;
}
inline const auto specs=[]{
    std::array<Spec,parameterCount> s={{
    {"Voice","",0,2,1,{"Clean","High Gain","Crunch"}},
    {"Input","dB",-24,24,0}, {"Drive","",0,10,7},
    {"Bass","",0,10,4}, {"Mid","",0,10,5}, {"Treble","",0,10,5.5},
    {"Output","dB",-36,6,-12}, {"Impulse response","",0,1,1,{"Off","On"}},
    {"A to B Low Cut","Hz",0,450,150}, {"A to B High Cut","Hz",0,18000,8500},
    {"B to C Low Cut","Hz",0,450,105}, {"B to C High Cut","Hz",0,18000,6800},
    {"C to D Low Cut","Hz",0,450,55}, {"C to D High Cut","Hz",0,18000,10500},
    {"Bypass","",0,1,0,{"Off","On"}},
    {"Presence","",0,10,5},
    {"A to B Gain","dB",-24,12,0}, {"B to C Gain","dB",-24,12,0}, {"C to D Gain","dB",-24,12,0},
    {"Input Low Cut","Hz",0,450,0}, {"Input High Cut","Hz",0,18000,0},
    slopeSpec("Input Low Cut Slope"), slopeSpec("Input High Cut Slope"),
    slopeSpec("A to B Low Cut Slope"), slopeSpec("A to B High Cut Slope"),
    slopeSpec("B to C Low Cut Slope"), slopeSpec("B to C High Cut Slope"),
    slopeSpec("C to D Low Cut Slope"), slopeSpec("C to D High Cut Slope"),
    {"Pedal","",0,1,0,{"Off","On"}},{"Pedal Bass","dB",-12,12,0},
    {"Pedal Mid","dB",-12,12,0},{"Pedal Mid Frequency","Hz",250,2000,800},
    {"Pedal Treble","dB",-12,12,0},{"Pedal Drive","",0,10,0},{"Pedal Level","dB",-12,18,0}
    }};
    const char* stage[]={"Input","A-B","B-C","C-D","Post"};
    constexpr double hz[]={70,200,600,1800,5000,12000};
    for(int i=0;i<=postStage;i++){
        s[eqSwitch(i)]={std::string(stage[i])+" EQ Bypass","",0,1,0,{"Active","Bypassed"}};
        for(int b=0;b<6;b++){
            auto name=std::string(stage[i])+" EQ "+std::to_string(b+1)+" ";
            int j=slot(i,b);
            s[j]={name+"Enabled","",0,1,0,{"Off","On"}};
            s[j+1]={name+"Shape","",0,4,0,{"Bell","High-pass","Low shelf","Low-pass","High shelf"}};
            s[j+2]={name+"Frequency","Hz",20,20000,hz[b]};
            s[j+3]={name+"Gain","dB",-24,24,0};
            s[j+4]={name+"Q","",.25,12,1};
            s[j+5]={name+"Slope","",0,3,1,{"6 dB/oct","12 dB/oct","18 dB/oct","24 dB/oct"}};
        }
    }
    s[master]={"Master","",0,10,5};
    s[sag]={"Sag","",0,10,4};
    s[depth]={"Depth","",0,10,0};
    // Percent change in positive headroom. Negative headroom moves oppositely.
    s[biasA]={"Stage A Bias","%",-50,50,12};
    s[biasB]={"Stage B Bias","%",-50,50,24};
    s[biasC]={"Stage C Bias","%",-50,50,-16};
    s[biasD]={"Stage D Bias","%",-50,50,7.5};
    s[powerBias]={"Power Amp Bias","%",-50,50,5};
    s[midNetwork]={"Mid Network","",0,1,0,{"Standard","Loaded"}};
    s[slopeR]={"Slope Resistor","kOhm",22,120,47};
    s[trebleCap]={"Treble Capacitor","pF",180,820,680};
    s[negativeFeedback]={"Negative Feedback","",0,10,2};
    s[presenceFreq]={"Presence Frequency","Hz",1000,8000,3600};
    s[depthFreq]={"Depth Frequency","Hz",50,200,105};
    return s;
}();
inline bool isCut(int i){return (i>=abLow && i<=cdHigh) || i==inputLow || i==inputHigh;}
// Keep High Gain at the original Tight automation position.
constexpr int voiceOrder[]={0,2,1};
inline double snap(int id,double n) {
    int s=specs[id].steps();
    return s?std::round(n*s)/s:n;
}
// VST3 StringListParameter partitions [0,1] into equal-width buckets.
// Some hosts send bucket interiors rather than the discrete tick values.
inline double hostValue(int id,double value) {
    const double n=std::clamp(value,0.,1.);
    const int s=specs[id].steps();
    return s?std::min(s,int(n*(s+1)))/double(s):n;
}
inline double plain(int id,double n){return specs[id].plain(snap(id,n));}
inline const Values defaults=[] {
    Values v{};
    for(int i=0;i<parameterCount;++i)v[i]=specs[i].norm(specs[i].initial);
    return v;
}();
}
