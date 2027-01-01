// Standalone, synthetic stereo test of convolution and the complete engine.
// Build once normally and once with -DDUNDASAMP_FORCE_SCALAR_IR.
#include "Impulse.h"
#include <chrono>
#include <cstdio>
#include <random>
#include <cstring>
using namespace dundasamp;

static uint64_t hashSample(uint64_t hash,double x){
    uint64_t bits;
    std::memcpy(&bits,&x,sizeof bits);
    return (hash^bits)*1099511628211ULL;
}
int main(){
    std::mt19937 rng(571);
    std::uniform_real_distribution<double> random(-.3,.3);
    constexpr int frames=96000;
    std::vector<Pair> input(frames);
    for(auto& p:input)p={random(rng),random(rng)};
    for(int taps:{0,128,2048,12000,32768}){
        // Maximum-duration (250 ms) example at 48 kHz and max taps at 192 kHz.
        double rate=taps==32768?192000:48000;
        IR ir;
        ir.rate=int(rate);ir.channels=2;ir.samples.resize(taps*2);
        for(auto& x:ir.samples)x=float(random(rng)*.05);
        for(bool full:{false,true}){
            std::vector<double> times;
            uint64_t hash=0;
            for(int pass=0;pass<5;pass++){
                Bank bank(ir,rate);
                Engine engine;engine.reset(rate);engine.set(defaults);
                auto render=[&](Pair x){
                    return full?engine.process(x,2,[&](Pair p){return bank.process(p);}):bank.process(x);
                };
                for(int i=0;i<4000;i++)render(input[i]);
                uint64_t h=1469598103934665603ULL;
                auto start=std::chrono::steady_clock::now();
                for(auto x:input){
                    Pair y=render(x);
                    h=hashSample(hashSample(h,y[0]),y[1]);
                }
                auto end=std::chrono::steady_clock::now();
                times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
                if(pass==0)hash=h;
                else if(hash!=h)return 2;
            }
            std::sort(times.begin(),times.end());
            std::printf("%5d %s %.3f ms %016llx\n",taps,full?"amp":"fir",times[2],
                        static_cast<unsigned long long>(hash));
        }
    }
}
