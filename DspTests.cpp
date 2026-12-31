#include "Impulse.h"
#include <cstdio>
#include <random>
#include <limits>
using namespace dundasamp;
void check(bool value,const char* reason){
    if(!value){std::fprintf(stderr,"FAILED %s\n",reason);std::exit(1);}
}
int main(){
    std::mt19937 rng(571);
    std::uniform_real_distribution<double> noise(-.3,.3);
    auto raw=[](Pair x){return x;};
    for(int mode:{0,1})for(int id=abGain;id<=cdGain;id++)for(double trim:{-24.,0.,12.}){
        Shape a{},b{};
        auto v=defaults;v[voice]=specs[voice].norm(mode);
        a.set(v,48000);v[id]=specs[id].norm(trim);b.set(v,48000);
        for(int stage=0;stage<4;stage++)
            check(std::abs(b.g[stage]/a.g[stage]-(stage==id-abGain+1?gain(trim):1.))<1.e-12,"isolated stage gain");
    }
    for(double rate:{44100.,48000.,96000.,192000.}){
        Engine engine;
        for(auto id:{voice,bypass}){
            Values v=defaults;v[id]=1;
            engine.reset(rate);engine.set(v);
            for(int i=0;i<1000;i++){
                auto y=engine.process(Pair{i==0?.99:0.,i==3?-2.:0.},2,raw);
                check(y[0]==(i==20?.99:0.) && y[1]==(i==23?-2.:0.),"unity impulse");
            }
        }
        engine.reset(rate);engine.set(defaults);
        for(int n=0;n<30000;n++){
            if(n%127==0){
                Values v=defaults;
                for(int i=1;i<bypass;i++)v[i]=double(rng()%2);
                for(int i=abGain;i<=cdGain;i++)v[i]=double(rng()%2);
                v[presence]=double(rng()%2);
                engine.set(v);
            }
            double x=n%11?noise(rng):std::numeric_limits<double>::quiet_NaN();
            auto y=engine.process(Pair{x,0},2,raw);
            check(std::isfinite(y[0]) && y[1]==0,"automation, NaN guard and isolation");
        }
        for(int i=0;i<int(rate*2);i++){
            auto y=engine.process(Pair{0,0},2,raw);
            if(i>rate*1.9)check(std::abs(y[0])<1.e-12,"decay");
        }
    }
    // A low-level 3.6 kHz probe measures only the new post-drive band.
    auto response=[&](double control){
        Engine e;Values v=defaults;v[voice]=0;v[presence]=control;
        e.reset(48000);e.set(v);double power=0;
        for(int i=0;i<24000;i++){
            double x=1.e-5*std::sin(2*pi*3600*i/48000);
            double y=e.process({x,x},2,raw)[0];
            if(i>=12000)power+=y*y;
        }
        return power;
    };
    const double neutral=response(.5);
    check(std::abs(10*std::log10(response(1)/neutral)-6)<.001,"presence boost");
    check(std::abs(10*std::log10(response(0)/neutral)+6)<.001,"presence cut");
    for(int n:{1,127,128,129,255,256,257,2049,12000,32768}){
        FIR f;std::vector<double> taps(n);
        for(double& t:taps)t=noise(rng);
        f.prepare(taps);
        for(int i=0;i<n+512;i++){
            double y=f.process(i==17?1.:0.);
            check(std::abs(y-(i>=17&&i<n+17?taps[i-17]:0))<1.e-10,"partition boundary");
        }
        f.reset();
        for(int i=0;i<1024;i++)check(f.process(0)==0,"reset");
    }
    IR unit;unit.rate=48000;unit.channels=1;unit.samples={1};
    check(unit.valid() && unit.resample(0,48000)==unit.resample(1,48000),"mono");
    Exchange banks;banks.reset(48000);banks.post(unit,48000);banks.begin();
    check(banks.process({.5,.75})==Pair{.5,.75},"delta IR");
    unit.samples={0.5f};
    banks.post(unit,48000);banks.begin();
    double last=1;
    for(int i=0;i<600;i++){
        auto y=banks.process({1,1});
        check(y[0]<=last && last-y[0]<.002 && y[0]==y[1],"live change");last=y[0];
    }
    check(last==.5,"settled");
    std::puts("Signal path, stability, latency, convolution and live swap passed.");
}
