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
    abGain, bcGain, cdGain, parameterCount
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
inline const Spec specs[parameterCount]={
    {"Voice","",0,2,1,{"Clean","Tight","Unity"}},
    {"Input","dB",-24,24,0}, {"Drive","",0,10,7},
    {"Bass","",0,10,4}, {"Mid","",0,10,5}, {"Treble","",0,10,5.5},
    {"Output","dB",-36,6,-12}, {"Impulse response","",0,1,1,{"Off","On"}},
    {"A to B Low Cut","Hz",0,450,150}, {"A to B High Cut","Hz",0,18000,8500},
    {"B to C Low Cut","Hz",0,450,105}, {"B to C High Cut","Hz",0,18000,6800},
    {"C to D Low Cut","Hz",0,450,55}, {"C to D High Cut","Hz",0,18000,10500},
    {"Bypass","",0,1,0,{"Off","On"}},
    {"Presence","",0,10,5},
    {"A to B Gain","dB",-24,12,0}, {"B to C Gain","dB",-24,12,0}, {"C to D Gain","dB",-24,12,0}
};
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
