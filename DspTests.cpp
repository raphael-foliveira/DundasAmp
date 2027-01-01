#include "Impulse.h"
#include "Presets.h"
#include "StackResponse.h"
#include <cstdio>
#include <random>
#include <limits>
using namespace dundasamp;
void check(bool value,const char* reason){
    if(!value){std::fprintf(stderr,"FAILED %s\n",reason);std::exit(1);}
}
int main(){
    // Reference is the independent complex six-node solution in CircuitFit.py
    // at bilinearly warped frequencies, with the fixed x2 recovery.
    constexpr double referenceGain[3][5]={
        {1.0786049386327,0.7009813582199,0.7832088582760,1.1691479693936,1.2245704328073},
        {1.0668352369203,0.6626231451772,0.6674554604069,1.1237350794285,1.2151198560525},
        {1.0548696609081,0.7034465342552,0.8094674599532,1.2170480711657,1.2846069325745},
    };
    for(int mode=0;mode<3;mode++){
        ToneMatrix matrix;
        matrix.set(mode==2,47,mode==2?570:mode==1?500:680,.4,.5,.55,192000);
        StackResponse plot(matrix,192000);
        constexpr double hz[]={80,400,790,3000,7200};
        for(int i=0;i<5;i++){
            check(std::abs(gain(plot.dbAt(hz[i]))-referenceGain[mode][i])<1.e-7,"stack graph vs nodal reference");
            ToneMemory state;
            double energy=0;
            for(int n=0;n<38400;n++){
                double y=state.run(std::sin(2*pi*hz[i]*n/192000),matrix);
                if(n>=19200)energy+=y*y;
            }
            check(std::abs(std::sqrt(energy/9600)-referenceGain[mode][i])<1.e-6,"passive circuit response");
        }
    }
    for(double sr:{176400.,192000.,384000.,768000.})for(bool loaded:{false,true})
    for(double resistance:{22.,27.,47.,100.,120.})for(double cap:{180.,250.,470.,820.}){
        ToneMatrix matrix;
        matrix.set(loaded,resistance,cap,.5,.5,.5,sr);
        StackResponse plot(matrix,sr);
        for(double hz:{40.,105.,500.,2000.,12000.}){
            double db=plot.dbAt(hz);
            check(std::isfinite(db) && db<6.03 && db>-40,"finite passive response");
        }
    }
    std::mt19937 rng(571);
    std::uniform_real_distribution<double> noise(-.3,.3);
    auto raw=[](Pair x){return x;};
    for(auto& preset:factoryPresets){
        auto v=defaults; v[irOn]=0; v[bypass]=1; v[pedalOn]=1; v[slot(2,4)]=1; v[postBandStart]=1;
        preset.recall([&](int id,double n){v[id]=n;});
        check(preset.matches(v) && v[irOn]==0 && v[bypass]==1 && v[pedalOn]==1 && v[slot(2,4)]==1 && v[postBandStart]==1,
              "factory presets keep bypass, IR, pedal and graphic EQ");
        for(size_t i=0;i<preset.data.size();++i){
            int id=presetIds[i];
            check(std::abs(plain(id,v[id])-preset.data[i])<1.e-6,"preset in range");
        }
        v[drive]=0;check(!preset.matches(v),"custom state");
    }
    for(int mode:voiceOrder)for(int id=abGain;id<=cdGain;id++)for(double trim:{-24.,0.,12.}){
        Shape a{},b{};
        auto v=defaults;v[voice]=specs[voice].norm(mode);
        a.set(v,48000);v[id]=specs[id].norm(trim);b.set(v,48000);
        for(int stage=0;stage<4;stage++)
            check(std::abs(b.g[stage]/a.g[stage]-(stage==id-abGain+1?gain(trim):1.))<1.e-12,"isolated stage gain");
    }
    for(double rate:{44100.,48000.,96000.,192000.}){
        Engine engine;
        for(int mode:voiceOrder){
            Values v=defaults;v[voice]=specs[voice].norm(mode);v[bypass]=1;
            v[inputLow]=.5;v[inputHigh]=.6;
            engine.reset(rate);engine.set(v);
            for(int i=0;i<1000;i++){
                auto y=engine.process(Pair{i==0?.99:0.,i==3?-2.:0.},2,raw);
                check(y[0]==(i==20?.99:0.) && y[1]==(i==23?-2.:0.),"power bypass");
            }
        }
        engine.reset(rate);engine.set(defaults);
        for(int n=0;n<30000;n++){
            if(n%127==0){
                Values v=defaults;v[midNetwork]=rng()%2;v[slopeR]=(n/127)%2;v[trebleCap]=1-v[slopeR];
                v[negativeFeedback]=(n/127)%2;
                v[depthFreq]=(n/127)%2;v[presenceFreq]=1-v[depthFreq];
                for(int i=1;i<bypass;i++)v[i]=double(rng()%2);
                for(int i=abGain;i<eqBypass;i++)v[i]=double(rng()%2);
                // Alternate filter types, gains and slopes at audio block boundaries.
                for(int stage=0;stage<=postStage;stage++){
                    auto b=slot(stage,0);
                    v[b]=1;v[b+bandKind]=(rng()%5)/4.;v[b+bandSlope]=(rng()%4)/3.;
                    v[b+bandDb]=double(rng()%2);v[b+bandHz]=(rng()%2)?.02:.90;
                }
                v[voice]=(rng()%3)*.5;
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
    // A resonant 20 Hz node can ring longer than the old two-second
    // settling window. Exercise those extremes separately with all slots.
    {
        Engine engine;engine.reset(48000);
        for(int n=0;n<48000;n++){
            if(n%127==0){
                auto v=defaults;
                for(int i=bandStart;i<parameterCount;i++)v[i]=double(rng()%2);
                engine.set(v);
            }
            auto out=engine.process({noise(rng),0.},2,raw);
            check(std::isfinite(out[0]) && std::abs(out[0])<100. && out[1]==0,"EQ automation extremes");
        }
        engine.set(defaults);
        for(int n=0;n<96000;n++){
            double y=engine.process({0.,0.},1,raw)[0];
            if(n>=95000)check(std::abs(y)<1.e-12,"EQ bypass decay");
        }
    }
    for(int type=0;type<5;type++)for(int order=1;order<=4;order++){
        auto v=defaults;int b=slot(1,0);
        v[b]=1;v[b+bandKind]=type/4.;v[b+bandSlope]=(order-1)/3.;
        v[b+bandHz]=specs[b+bandHz].norm(1500.);
        v[b+bandQ]=specs[b+bandQ].norm(2.);
        v[b+bandDb]=specs[b+bandDb].norm(12.);
        StageEQ eq;eq.set(v,1,192000);StageState state;
        double power=0;
        for(int n=0;n<16384;n++){
            double y=state.run(std::sin(2*pi*1500*n/192000),eq);
            if(n>=8192)power+=y*y;
        }
        double expected=isPass(type)?20*std::log10(order==1?smoothQ:2.):type==Bell?12.:6.;
        check(std::abs(10*std::log10(power/4096)-expected)<1.e-5,"EQ gain at corner");
    }
    // An enabled but flat pedal at zero drive must remain perfectly clean.
    Tone tone{};tone.prepare(48000);
    Pedal pedal;Shape shape;
    Values v=defaults;v[pedalOn]=1.;shape.set(v,48000);
    for(int n=0;n<4096;n++){
        double x=noise(rng);check(pedal.process(x,tone,shape.pedal)==x,"flat pedal");
    }
    for(double dB:{-12.,6.,12.}){
        v[pedalMid]=specs[pedalMid].norm(dB);
        shape.set(v,48000);pedal={};double energy=0;
        for(int n=0;n<48000;n++){
            double x=std::sin(2*pi*800*n/192000);
            double y=pedal.process(x,tone,shape.pedal);
            if(n>=24000)energy+=y*y;
        }
        check(std::abs(10*std::log10(energy/12000)-dB)<.001,"pedal mid gain");
    }
    // Compare the corner against the exact same path with the cut off.
    for(bool driven:{false,true})for(int id:{inputLow,inputHigh})for(int steep:{0,1}){
        double hz=id==inputLow?120.:8000.;
        auto probe=[&](bool enabled,double frequency){
            Engine e;Values v=defaults;v[voice]=0;v[id]=specs[id].norm(enabled?hz:0);
            if(!driven)v[master]=0;
            v[id==inputLow?inputLowSlope:inputHighSlope]=steep;
            e.reset(48000);e.set(v);double energy=0;
            for(int n=0;n<24000;n++){
                // Stay above the 1e-12 energy floor in the power amp level detector.
                double x=(driven?1.e-4:1.e-6)*std::sin(2*pi*frequency*n/48000);
                auto y=e.process({x,0.},1,raw)[0];
                if(n>=12000)energy+=y*y;
            }
            return energy;
        };
        double ratio=probe(true,hz)/probe(false,hz);
        std::printf("corner %.0f Hz power %d ratio %.9f\n",hz,driven,ratio);
        check(std::abs(ratio-.5)<1.e-5,"input filter corner");
    }
    // Probe one decade beyond each cutoff at the oversampled rate.
    for(bool hp:{false,true})for(int steep:{0,1}){
        Cut c;double power=0,rate=192000,hz=hp?300:600,f=hp?30:6000;
        for(int n=0;n<96000;n++){
            double x=std::sin(2*pi*f*n/rate);
            double y=c.process(x,pole(hz,rate),1,steep,hp);
            if(n>=48000)power+=y*y;
        }
        check(std::abs(10*std::log10(power/24000)+(steep?40:20))<.15,"stopband slope");
    }
    // A low-level 3.6 kHz probe measures only the new post-drive band.
    auto response=[&](double control){
        Engine e;Values v=defaults;v[voice]=0;v[master]=0;v[presence]=control;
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
    // Compare the packed complex multiply/add with the scalar expression
    // over many accumulated partitions, without changing summation order.
    {
        FIR::Block got{},reference{},part{},history{};
        for(int partition=0;partition<64;partition++){
            for(int j=0;j<FIR::N;j++){
                part[j]={noise(rng)*128,noise(rng)*128};
                history[j]={noise(rng)*128,noise(rng)*128};
                reference[j]+=part[j]*history[j];
            }
            FIR::accumulate(got,part,history);
            for(int j=0;j<FIR::N;j++)
                check(got[j]==reference[j],"complex partition sum equals scalar");
        }
    }
    // Dense excitation across block boundaries, including the longest IR.
    // A short nonzero input keeps the independent direct reference cheap.
    for(int n:{129,2049,12000,32768}){
        FIR f;std::vector<double> taps(n),input(257);
        for(auto& x:taps)x=noise(rng)*.05;
        for(auto& x:input)x=noise(rng);
        f.prepare(taps);
        for(int i=0;i<n+int(input.size())+256;i++){
            double expected=0;
            for(int j=std::max(0,i-n+1);j<=std::min(i,int(input.size())-1);j++)
                expected+=input[j]*taps[i-j];
            double got=f.process(i<int(input.size())?input[i]:0.);
            check(std::abs(got-expected)<1.e-10,"dense convolution vs direct reference");
        }
    }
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
