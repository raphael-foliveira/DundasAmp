#pragma once
#include "Params.h"
#include "LevelMeter.h"

namespace dundasamp {
constexpr double pi=3.14159265358979323846;
constexpr int latency=20;
using Pair=std::array<double,2>;
inline double gain(double dB){return std::exp(.11512925464970229*dB);}
inline double safe(double x){return std::abs(x)<1.e6?x:0.;}
inline double pole(double hz,double rate){
    double g=std::tan(pi*std::min(hz,.44*rate)/rate);
    return g/(1+g);
}
struct OnePole {
    double z=0;
    double low(double x,double k){
        double v=(x-z)*k,y=z+v;
        z=y+v;
        if(std::abs(z)<1.e-24)z=0;
        return y;
    }
};

// Run both slopes in parallel so a switch crossfades warm outputs.
// The second-order Butterworth is a trapezoidal state-variable filter.
// k=g/(1+g), with g=tan(pi*f/fs). Both responses are -3 dB at f.
struct Cut {
    OnePole gentle;
    double s1=0,s2=0;
    double process(double x,double k,double active,double steep,bool highpass){
        double mild=gentle.low(x,k);
        if(highpass)mild=x-mild;
        constexpr double damping=1.4142135623730951;
        const double h=1-k,den=h*h+damping*k*h+k*k;
        double band=(h*h*s1+k*h*(x-s2))/den;
        double low=s2+(k*h*s1+k*k*(x-s2))/den;
        s1=2*band-s1;s2=2*low-s2;
        if(std::abs(s1)<1.e-24)s1=0;
        if(std::abs(s2)<1.e-24)s2=0;
        double sharp=highpass?x-damping*band-low:low;
        double filtered=mild+steep*(sharp-mild);
        return x+active*(filtered-x);
    }
};

// Odd phase of the same two halfbands used by the JSFX. The even phase
// consists of a delay only. The decimator reads the previous odd input.
constexpr double outer[] = {-.000407424612603411,.00231343125374715,
    -.00765090423290350,.01953680308389427,-.04291323601276519,
    .08759559042989883,-.185853036668395,.6273787767591268};
constexpr double inner[] = {-.00362447315412424,.03120835200363959,
    -.13240562947543055,.6048217506259151};
template<int N> struct Halfband {
    double up[2*N]{},down[2*N]{},delay[N]{};
    static double fir(const double* h){
        const auto* taps=N==8?outer:inner;
        double y=0;
        for(int i=0;i<N;i++)y+=taps[i]*(h[i]+h[2*N-1-i]);
        return y;
    }
    template<size_t M> static void push(double (&h)[M],double x){
        for(int i=int(M)-1;i>0;i--)h[i]=h[i-1];
        h[0]=x;
    }
    template<typename Fn> double run(double x,Fn process){
        double even=up[N-1];
        push(up,x);
        double a=process(even);
        double b=process(fir(up));
        return decimate(a,b);
    }
    double decimate(double a,double b){
        double y=.5*(delay[N-1]+fir(down));
        push(delay,a);push(down,b);
        return y;
    }
};
struct Tone {
    double pedalLowK,pedalHighK,splitK,smoothK;
    double dc1,dc4,attack,release;
    void prepare(double rate){
        pedalLowK=pole(180,4*rate);pedalHighK=pole(2600,4*rate);
        splitK=pole(720,4*rate);smoothK=pole(4400,4*rate);
        dc1=pole(20,rate);dc4=pole(12,4*rate);
        attack=1-std::exp(-1/(.012*rate));release=1-std::exp(-1/(.135*rate));
    }
};
struct Boost {
    double mix=0,bass=0,mid=0,freq=0,top=0,push=0,driveMix=0,level=1;
};
#include "StageEQ.h"
#include "ToneStack.h"
struct Shape {
    StageEQ stageEQ[postStage+1];
    ToneMatrix stack;
    Boost pedal;
    double powerMix=0,push=0,droop=0,resonance=0;
    double loopGain=0;
    // Native and 4x paths have different bilinear warping.
    double upperK[2]{},lowerK[2]{};
    double bias[5]{};
    double g[4]{},attackGain=0,cut[8]{},on[8]{},steep[8]{},level=0,wet=0,ir=0;
    void set(const Values& v,double rate){
        auto p=[&](int i){return plain(i,v[i]);};
        for(int i=0;i<=postStage;i++)stageEQ[i].set(v,i,4*rate);
        for(int i=0;i<5;i++)bias[i]=p(biasA+i)/100.;
        double in=p(inputTrim),d=p(drive);
        const int mode=int(p(voice));
        double amount=p(pedalDrive);
        powerMix=std::min(1.,p(master));
        push=.24*(gain(2.8*p(master))-1);
        droop=.1*p(sag);
        resonance=gain(.8*p(depth))-1;
        loopGain=.2*p(negativeFeedback);
        for(int i=0;i<2;i++){
            double sr=i?4*rate:rate;
            upperK[i]=pole(p(presenceFreq),sr);
            lowerK[i]=pole(p(depthFreq),sr);
        }
        pedal={p(pedalOn),gain(p(pedalBass))-1,gain(p(pedalMid))-1,
               pole(p(pedalFreq),4*rate),gain(p(pedalTop))-1,
               1+.24*amount*amount,std::min(1.,amount),gain(p(pedalLevel))};
        if(mode==0){
            g[0]=gain(in-3+1.2*d);g[1]=gain(.45*d);g[2]=gain(.35*d);g[3]=gain(1+.2*d);
        }else if(mode==2){
            // Crunch keeps A/B comparatively open. C/D share the breakup.
            g[0]=gain(in+1.45*d);g[1]=gain(.5+.60*d);g[2]=gain(1+.70*d);g[3]=gain(2+.55*d);
        }else{
            g[0]=gain(in+4+2.15*d);g[1]=gain(5+1.40*d);g[2]=gain(4+1.05*d);g[3]=gain(3+.45*d);
        }
        // Combine each interstage trim with the destination stage drive.
        // The product is smoothed before it hits the nonlinear transfer.
        for(int i=0;i<3;i++)g[i+1]*=gain(p(abGain+i));
        stack.set(p(midNetwork)>.5,p(slopeR),p(trebleCap),v[bass],v[middle],v[treble],4*rate);
        for(int i=0;i<8;i++){
            double hz=p(i<2?inputLow+i:abLow+i-2);
            steep[i]=p(inputLowSlope+i);
            cut[i]=pole(std::max(i%2?100.:5.,hz),4*rate);
            on[i]=hz>0;
        }
        attackGain=gain((p(presence)-5)*1.2)-1;
        level=gain(p(outputTrim));wet=p(bypass)<.5;ir=p(irOn);
    }
    bool advance(const Shape& t,double k){
        bool active=false;
        auto chase=[&](double& x,double y){
            if(std::abs(y-x)<1.e-9)x=y;
            else{x+=k*(y-x);active=true;}
        };
        for(int i=0;i<5;i++)chase(bias[i],t.bias[i]);
        for(int i=0;i<4;i++)chase(g[i],t.g[i]);
        chase(attackGain,t.attackGain);
        for(int i=0;i<8;i++){chase(cut[i],t.cut[i]);chase(on[i],t.on[i]);chase(steep[i],t.steep[i]);}
        for(int i=0;i<=postStage;i++)stageEQ[i].advance(t.stageEQ[i],chase);
        for(int r=0;r<4;r++)for(int c=0;c<4;c++)chase(stack.row[r][c],t.stack.row[r][c]);
        auto& b=t.pedal;
        chase(pedal.mix,b.mix);chase(pedal.bass,b.bass);chase(pedal.mid,b.mid);
        chase(pedal.freq,b.freq);chase(pedal.top,b.top);chase(pedal.push,b.push);
        chase(pedal.driveMix,b.driveMix);chase(pedal.level,b.level);
        chase(powerMix,t.powerMix);chase(push,t.push);
        chase(loopGain,t.loopGain);
        for(int i=0;i<2;i++){
            chase(upperK[i],t.upperK[i]);
            chase(lowerK[i],t.lowerK[i]);
        }
        chase(droop,t.droop);chase(resonance,t.resonance);
        chase(level,t.level);chase(wet,t.wet);chase(ir,t.ir);
        return active;
    }
};
// The EQ and clipping path are independent of the four amp stages.
// Keep low notes in the direct path while the upper band drives the clipper.
struct Pedal {
    OnePole low,high,split,smooth;
    double s1=0,s2=0;
    double process(double x,const Tone& t,const Boost& b){
        double y=x+b.bass*low.low(x,t.pedalLowK);
        constexpr double damping=1.25; // constant peak, Q = 0.8
        const double k=b.freq,h=1-k,den=h*h+damping*k*h+k*k;
        double band=(h*h*s1+k*h*(y-s2))/den;
        double lp=s2+(k*h*s1+k*k*(y-s2))/den;
        s1=2*band-s1;s2=2*lp-s2;
        if(std::abs(s1)<1.e-24)s1=0;
        if(std::abs(s2)<1.e-24)s2=0;
        y+=b.mid*damping*band;
        y+=b.top*(y-high.low(y,t.pedalHighK));
        double u=(y-split.low(y,t.splitK))*b.push;
        double clipped=u/std::sqrt(1+16*u*u);
        double od=smooth.low(y+clipped,t.smoothK);
        y+=b.driveMix*(od-y);
        return x+b.mix*(y*b.level-x);
    }
};
// Trapezoidal state variable bandpass. Normalized peak gain remains
// unity while the center moves, including at the native-rate Nyquist guard.
struct PowerBand {
    double s1=0,s2=0;
    double run(double x,double k,double damping){
        double h=1-k,den=h*h+damping*k*h+k*k;
        double bp=(h*h*s1+k*h*(x-s2))/den;
        double lp=s2+(k*h*s1+k*k*(x-s2))/den;
        s1=2*bp-s1;s2=2*lp-s2;
        if(std::abs(s1)<1.e-24)s1=0;
        if(std::abs(s2)<1.e-24)s2=0;
        return damping*bp;
    }
};
struct TonePath {
    PowerBand upper,lower;
    double process(double y,const Shape& p,int os){
        y+=p.attackGain*upper.run(y,p.upperK[os],1.);
        return y+p.resonance*lower.run(y,p.lowerK[os],1/.85);
    }
};
// Bias redistributes headroom without adding a DC input or changing
// the slope at the origin. The power-stage reference stays centered.
inline double headroom(double x,double bias){return x<0?1-bias:1+bias;}
// Solve v = x + k*(x - F(v)) without adding a sample of delay.
// Work in ratios r=v/x so the solver never divides by the input. The
// derivative of F is supply*(1+(u*r)^4)^(-5/4), hence the denominator
// is always >= 1. Keep the level reference outside this feedback loop.
inline double powerScale(double u,double ref,double bias,double k,double supply){
    u/=headroom(u,bias);
    double r=1;
    if(k>0)for(int i=0;i<4;i++){
        double a=u*r;
        double q=1/(1+a*a*a*a),s=supply*std::sqrt(std::sqrt(q));
        double step=(1+k-r*(1+k*s))/(1+k*s*q);
        r+=step;
        if(std::abs(step)<1.e-9)break;
    }
    u*=r;
    return supply*r*std::sqrt(std::sqrt((1+ref*ref*ref*ref)/(1+u*u*u*u)));
}
// A leaky estimate of load reduces headroom during sustained current draw.
struct PowerAmp {
    double load=0;
    double run(double x,const Tone& t,const Shape& p){
        double z=x*p.push,square=z*z;
        double demand=square/(1+square);
        load+=(demand-load)*(demand>load?t.attack:t.release);
        if(load<1.e-24)load=0;
        const double drop=p.droop*load;
        double u=z/(1-.46*drop),ref=.5*p.push;
        return x*powerScale(u,ref,p.bias[4],p.loopGain,1-.13*drop);
    }
};
struct Channel {
    Pedal pedal;
    Halfband<8> up2;
    Halfband<4> up4;
    OnePole dcIn,dcPre,dcOut;
    Halfband<8> power2;
    Halfband<4> power4;
    TonePath baseTone,loudTone;
    PowerAmp power;
    OnePole pushedDC;
    double driven=0;
    Cut cuts[8];
    StageState filters[postStage+1];
    ToneMemory stack;
    double dry[latency]{};
    static double valve(double x,double bias){
        double u=x/headroom(x,bias);
        return x/std::sqrt(1+u*u);
    }
    double amp(double x,const Tone& t,const Tone& os,const Shape& p){
        x=std::clamp(x,-16.,16.);
        x-=dcIn.low(x,t.dc1);
        auto link=[&](int i,double y){
            y=cuts[i].process(y,p.cut[i],p.on[i],p.steep[i],true);
            int stage=i/2;
            y=filters[stage].run(y,p.stageEQ[stage]);
            ++i;
            y=cuts[i].process(y,p.cut[i],p.on[i],p.steep[i],false);
            return y;
        };
        auto pre=[&](double y){
            y=cuts[0].process(y,p.cut[0],p.on[0],p.steep[0],true);
            y=filters[0].run(y,p.stageEQ[0]);
            y=pedal.process(y,t,p.pedal);
            y=cuts[1].process(y,p.cut[1],p.on[1],p.steep[1],false);
            y=link(2,valve(y*p.g[0],p.bias[0]));
            y=link(4,valve(-y*p.g[1],p.bias[1]));
            y=link(6,valve(-y*p.g[2],p.bias[2]));
            y=valve(y*p.g[3],p.bias[3]);
            y-=dcPre.low(y,t.dc4);
            y=stack.run(y,p.stack);
            // Six coincident boosts can exceed +100 dB. Bound the power
            // input before the matching detector, leaving 18 dB headroom.
            return std::clamp(filters[postStage].run(y,p.stageEQ[postStage]),-8.,8.);
        };
        // Feed two phase-matched decimators from the same 4x preamp.
        // Both paths share the passive stack and Post EQ, even at Master zero.
        double powerSamples[4];int n=0;
        auto process=[&](double a){
            double raw=pre(a);
            powerSamples[n++]=power.run(loudTone.process(raw,p,1),os,p);
            return raw;
        };
        double clean=up2.run(x,[&](double u){return up4.run(u,process);});
        double first=power4.decimate(powerSamples[0],powerSamples[1]);
        double second=power4.decimate(powerSamples[2],powerSamples[3]);
        double pushed=power2.decimate(first,second);
        double y=baseTone.process(clean,p,0);
        driven=pushed-pushedDC.low(pushed,t.dc1);
        return y-dcOut.low(y,t.dc1);
    }
};
// Compare the same performance through the linear and driven paths.
// A shared correction preserves stereo balance. Follow knob moves quickly,
// then average more slowly than the supply recovery to keep its dynamics.
struct MasterMatch {
    double clean=0,drive=0,correction=1,fast=0,slow=0,slew=0,hold=0,last=0;
    int follow=0;
    void reset(double sr){
        clean=drive=last=0;correction=1;follow=0;hold=.18*sr;
        fast=1-std::exp(-1/(.004*sr));slow=1-std::exp(-1/(.28*sr));
        slew=1-std::exp(-1/(.002*sr));
    }
    double update(double reference,double pushed,double target){
        if(target!=last){follow=int(hold);last=target;}
        const double k=follow?fast:slow;
        if(follow)--follow;
        clean+=k*(reference-clean);drive+=k*(pushed-drive);
        if(clean<1.e-24)clean=0;
        if(drive<1.e-24)drive=0;
        double ratio=std::clamp(std::sqrt((clean+1.e-12)/(drive+1.e-12)),.25,4.);
        correction+=slew*(ratio-correction);
        return correction;
    }
};
struct Engine {
    MasterMatch match;
    LevelMeter inputMeter,outputMeter;
    double rate=48000,speed=0;
    Channel ch[2];
    Tone tone{},oversampledTone{};
    Shape cur,target;
    int pos=0;
    Values last{};
    bool fresh=true,moving=false;
    void reset(double sr){
        rate=sr;speed=1-std::exp(-1/(.008*rate));
        match.reset(rate);inputMeter.beginBlock();outputMeter.beginBlock();tone.prepare(rate);oversampledTone.prepare(4*rate);
        ch[0]={};ch[1]={};pos=0;fresh=true;moving=false;
    }
    void set(const Values& v){
        if(!fresh && last==v)return;
        last=v;target.set(v,rate);
        if(fresh)cur=target;
        moving=!fresh;fresh=false;
    }
    template<class Impulse> Pair process(Pair x,int channels,Impulse&& filter){
        if(moving)moving=cur.advance(target,speed);
        Pair raw{},dry{};
        for(int c=0;c<channels;c++){
            x[c]=safe(x[c]);dry[c]=ch[c].dry[pos];ch[c].dry[pos]=x[c];
            raw[c]=ch[c].amp(x[c],tone,oversampledTone,cur);
        }
        auto sq=[](double x){return x*x;};
        double makeup=match.update(.5*(sq(raw[0])+sq(raw[channels-1])),
            .5*(sq(ch[0].driven)+sq(ch[channels-1].driven)),target.push);
        for(int c=0;c<channels;c++)raw[c]+=cur.powerMix*(ch[c].driven*makeup-raw[c]);
        inputMeter.push(x[0],x[channels-1]);
        pos=(pos+1)%latency;
        Pair convolved=filter(raw);
        for(int c=0;c<channels;c++){
            double y=safe((raw[c]+cur.ir*(convolved[c]-raw[c]))*cur.level);
            x[c]=cur.wet==1?y:cur.wet==0?dry[c]:dry[c]+cur.wet*(y-dry[c]);
        }
        outputMeter.push(x[0],x[channels-1]);
        return x;
    }
};
}
