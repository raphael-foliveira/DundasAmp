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
        double y=.5*(delay[N-1]+fir(down));
        push(delay,a);push(down,b);
        return y;
    }
};
struct Tone {
    double dc1,dc4,bassK,topK,b0,a1,a2,p0,p1,p2;
    void prepare(double rate){
        dc1=pole(20,rate);dc4=pole(12,4*rate);
        bassK=pole(175,rate);topK=pole(2600,rate);
        double w=2*pi*790/rate,alpha=std::sin(w)/1.44;
        b0=alpha/(1+alpha);a1=-2*std::cos(w)/(1+alpha);a2=(1-alpha)/(1+alpha);
        // Parallel constant-peak bandpass. At a gain of zero the signal
        // passes unchanged. This targets pick attack below a typical IR rolloff.
        w=2*pi*std::min(3600.,.44*rate)/rate;alpha=std::sin(w)/2;
        p0=alpha/(1+alpha);p1=-2*std::cos(w)/(1+alpha);p2=(1-alpha)/(1+alpha);
    }
};
struct Shape {
    double g[4]{},eq[4]{},cut[6]{},on[6]{},level=0,wet=0,ir=0;
    void set(const Values& v,double rate){
        auto p=[&](int i){return plain(i,v[i]);};
        double in=p(inputTrim),d=p(drive);
        const int mode=int(p(voice));
        if(mode==0){
            g[0]=gain(in-3+1.2*d);g[1]=gain(.45*d);g[2]=gain(.35*d);g[3]=gain(1+.2*d);
        }else{
            g[0]=gain(in+4+2.15*d);g[1]=gain(5+1.40*d);g[2]=gain(4+1.05*d);g[3]=gain(3+.45*d);
        }
        // Combine each interstage trim with the destination stage drive.
        // The product is smoothed before it hits the nonlinear transfer.
        for(int i=0;i<3;i++)g[i+1]*=gain(p(abGain+i));
        for(int i=0;i<3;i++)eq[i]=gain((p(bass+i)-5)*(i==1?2.:1.6))-1;
        for(int i=0;i<6;i++){
            double hz=p(abLow+i);
            cut[i]=pole(std::max(i%2?100.:5.,hz),4*rate);
            on[i]=hz>0;
        }
        eq[3]=gain((p(presence)-5)*1.2)-1;
        level=gain(p(outputTrim));wet=mode!=2 && p(bypass)<.5;ir=p(irOn);
    }
    bool advance(const Shape& t,double k){
        bool active=false;
        auto chase=[&](double& x,double y){
            if(std::abs(y-x)<1.e-9)x=y;
            else{x+=k*(y-x);active=true;}
        };
        for(int i=0;i<4;i++)chase(g[i],t.g[i]);
        for(int i=0;i<4;i++)chase(eq[i],t.eq[i]);
        for(int i=0;i<6;i++){chase(cut[i],t.cut[i]);chase(on[i],t.on[i]);}
        chase(level,t.level);chase(wet,t.wet);chase(ir,t.ir);
        return active;
    }
};
struct Channel {
    Halfband<8> up2;
    Halfband<4> up4;
    OnePole dcIn,dcPre,dcOut,lo,hi,cuts[6];
    double s1=0,s2=0,p1=0,p2=0,dry[latency]{};
    static double valve(double x,double bias){
        double u=x/(x<0?1-bias:1+bias);
        return x/std::sqrt(1+u*u);
    }
    double amp(double x,const Tone& t,const Shape& p){
        x=std::clamp(x,-16.,16.);
        x-=dcIn.low(x,t.dc1);
        auto link=[&](int i,double y){
            y-=p.on[i]*cuts[i].low(y,p.cut[i]);
            return y+p.on[i+1]*(cuts[i+1].low(y,p.cut[i+1])-y);
        };
        auto pre=[&](double y){
            y=link(0,valve(y*p.g[0],.12));
            y=link(2,valve(-y*p.g[1],.24));
            y=link(4,valve(-y*p.g[2],-.16));
            y=valve(y*p.g[3],.075);
            return y-dcPre.low(y,t.dc4);
        };
        double y=up2.run(x,[&](double u){return up4.run(u,pre);});
        y+=p.eq[0]*lo.low(y,t.bassK);
        double m=t.b0*y+s1;
        s1=s2-t.a1*m;s2=-t.b0*y-t.a2*m;
        if(std::abs(s1)<1.e-24)s1=0;
        if(std::abs(s2)<1.e-24)s2=0;
        y+=p.eq[1]*m;
        y+=p.eq[2]*(y-hi.low(y,t.topK));
        double upper=t.p0*y+p1;
        p1=p2-t.p1*upper;p2=-t.p0*y-t.p2*upper;
        if(std::abs(p1)<1.e-24)p1=0;
        if(std::abs(p2)<1.e-24)p2=0;
        y+=p.eq[3]*upper;
        return y-dcOut.low(y,t.dc1);
    }
};
struct Engine {
    LevelMeter inputMeter,outputMeter;
    double rate=48000,speed=0;
    Channel ch[2];
    Tone tone{};
    Shape cur,target;
    int pos=0;
    Values last{};
    bool fresh=true,moving=false;
    void reset(double sr){
        rate=sr;speed=1-std::exp(-1/(.008*rate));
        inputMeter.beginBlock();outputMeter.beginBlock();tone.prepare(rate);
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
            raw[c]=ch[c].amp(x[c],tone,cur);
        }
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
