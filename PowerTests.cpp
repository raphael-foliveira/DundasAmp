#include "Dsp.h"
#include <cstdio>
#include <cstdlib>
using namespace dundasamp;
static void require(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"Power test: %s\n",why);std::exit(1);}
}
static double db(double a,double b){return 10*std::log10(a/b);}
int main(){
    constexpr int rate=48000,window=4800;
    double worst=0,step=0;
    auto direct=[](Pair x){return x;};
    // Measure each isolated knee, before the DC blocks and level matching.
    // Exactly one period of 1 kHz at the internal 192 kHz sample rate.
    Tone t;t.prepare(4*rate);
    auto harmonic=[&](int index,double amount){
        auto values=defaults;values[master]=.8;values[sag]=0;
        values[biasA+index]=specs[biasA+index].norm(amount);
        Shape shape;shape.set(values,rate);PowerAmp power;
        double fundamental=0,second=0;
        for(int n=0;n<192;n++){
            double phase=2*pi*n/192,x=std::sin(phase);
            double y=index==4?power.run(.55*x,t,shape):Channel::valve(1.25*x,shape.bias[index]);
            fundamental+=y*std::sin(phase);
            second+=y*std::cos(2*phase);
        }
        return second/fundamental;
    };
    for(int i=0;i<5;i++){
        double pos=harmonic(i,25),neg=harmonic(i,-25);
        double home=harmonic(i,specs[biasA+i].initial);
        require(std::abs(harmonic(i,0))<1.e-12,"centered knee");
        require(std::abs(pos)>.01 && std::abs(pos+neg)<1.e-12,"bias reverses second harmonic");
        require(std::abs(home)>.005,"factory bias");
        std::printf("bias %d H2 relative to fundamental: default %.6f, +25%% %.6f\n",i,home,pos);
    }
    // Verify the feedback output against its implicit equation, including
    // both bias extremes, all loop gains and severe clipping.
    for(double bias:{-.5,.05,.5})for(double supply:{.87,1.})for(int n=0;n<=20;n++){
        double k=.1*n;
        for(double x:{-12.,-1.,-.25,0.,.01,.5,.95,1.,2.,10.}){
            double out=x*powerScale(x,0,bias,k,supply);
            double drive=x+k*(x-out);
            double expected=drive*powerScale(drive,0,bias,0,supply);
            require(std::abs(out-expected)<1.e-10,"negative feedback solution");
        }
    }
    for(double center:{50.,105.,200.,1000.,3600.,8000.})for(int os:{0,1}){
        int sr=os?4*rate:rate;
        auto v=defaults;
        bool high=center>=1000;
        int id=high?presenceFreq:depthFreq;
        v[id]=specs[id].norm(center);v[high?presence:depth]=1;
        Shape p;p.set(v,rate);TonePath path;
        double energy=0;
        for(int i=0;i<sr/5;i++){
            double y=path.process(std::sin(2*pi*center*i/sr),p,os);
            if(i>=sr/10)energy+=y*y;
        }
        require(std::abs(db(energy,sr/20)-(high?6.:8.))<.001,"moving band center");
    }
    double previousH3=1;
    for(double k:{0.,.4,2.}){
        double fund=0,third=0;
        for(int n=0;n<192;n++){
            double phase=2*pi*n/192,x=.8*std::sin(phase);
            double y=x*powerScale(x,0,0,k,1);
            fund+=y*std::sin(phase);third+=y*std::sin(3*phase);
        }
        std::printf("Feedback %.1f, H3 %.5f%%\n",5*k,100*std::abs(third/fund));
        const double ratio=std::abs(third/fund);
        require(k==0?std::abs(ratio-.0267667)<1.e-6:ratio<.85*previousH3,"feedback reduces H3 at moderate drive");
        previousH3=ratio;
    }
    // Probe the factory power stage in isolation, before RMS compensation.
    Shape factory;factory.set(defaults,rate);
    require(factory.powerMix==1 && std::abs(factory.bias[4]-.05)<1.e-12 && std::abs(factory.droop-.4)<1.e-12,"factory operating point");
    double quietGain=0;
    for(double level:{.1,.5,1.}){
        PowerAmp p;double signal=0,h2=0,h3=0;
        for(int n=0;n<192000;n++){
            double phase=2*pi*(n%192)/192;
            double y=p.run(level*std::sin(phase),t,factory);
            if(n>=172800){
                signal+=y*std::sin(phase);h2+=y*std::cos(2*phase);h3+=y*std::sin(3*phase);
            }
        }
        double g=signal/(9600*level);
        if(level==.1)quietGain=g;
        double compression=20*std::log10(g/quietGain);
        std::printf("factory %.2f peak gain change %.4f dB, H2 %.5f%% H3 %.5f%%\n",
                    level,compression,100*std::abs(h2/signal),100*std::abs(h3/signal));
        if(level==.1)require(std::abs(h2/signal)<.0001 && std::abs(h3/signal)<.0001,"soft input stays clean");
        if(level==.5)require(compression<-.03 && compression>-.8 && std::abs(h2/signal)>.0001,"mild breakup");
        if(level==1.)require(compression<-1 && compression>-4 && std::abs(h2/signal)>.005,"loud input compresses");
    }
    // A held waveform creates DC at asymmetric clipping, which the output must reject.
    Engine dc;dc.reset(rate);auto offset=defaults;offset[master]=1.;
    for(int id=biasA;id<=powerBias;id++)offset[id]=1.;
    // Compare the initial settling period with the steady periodic output.
    // The linked gain detector averages energy with a 280 ms time constant.
    dc.set(offset);double early=0,mean=0,rawMean=0;
    for(int n=0;n<rate*3;n++){
        double x=.35*std::sin(2*pi*200*n/rate);
        double y=dc.process({x,x},2,direct)[0];
        if(n>=rate/2 && n<rate)early+=y/(rate/2);
        if(n>=rate*5/2){mean+=y/(rate/2);rawMean+=dc.ch[0].driven/(rate/2);}
    }
    std::printf("bias output mean initial %.9g settled %.9g driven %.9g\n",early,mean,rawMean);
    require(std::abs(early)<1.e-5 && std::abs(rawMean)<1.e-10,"DC settling and rejection before matching");
    require(std::abs(mean)<1.e-6,"DC rejection at extreme bias");
    // Synchronized RMS windows. Each 100 ms frame has 11 complete cycles.
    for(int mode:voiceOrder)for(double level:{.015,.125,.6}){
        auto v=defaults;v[voice]=mode*.5;v[drive]=mode==0?.3:mode==1?.7:.5;
        Engine e;e.reset(rate);
        double ref=0,settled=0,jump=0;
        for(int pos:{0,1,2,3,4,5,6,7,8,9,10,0,10,0}){
            v[master]=pos*.1;e.set(v);
            for(int frame=0;frame<4;frame++){
                double energy=0;
                for(int n=0;n<window;n++){
                    double x=level*(std::sin(2*pi*110*n/rate)+.18*std::sin(2*pi*660*n/rate));
                    double y=e.process({x,x},2,direct)[0];
                    require(std::isfinite(y),"finite");
                    energy+=y*y;
                }
                if(!ref){if(frame==3)ref=energy;continue;}
                double d=std::abs(db(energy,ref));
                if(frame==3)settled=std::max(settled,d);
                jump=std::max(jump,d);
            }
        }
        worst=std::max(worst,settled);step=std::max(step,jump);
        std::printf("voice %d, amplitude %.3f: settled %.4f dB, worst 100ms %.4f dB\n",mode,level,settled,jump);
    }
    std::printf("max settled %.4f dB, max change %.4f dB\n",worst,step);
    require(worst<.25,"settled level");
    require(step<1.,"level jumps");
    // With the power stage bypassed, feedback is inaudible. A flat
    // Presence or Depth control likewise has no frequency dependency.
    {
        Engine a,b;a.reset(rate);b.reset(rate);
        auto v=defaults;v[master]=0;a.set(v);
        v[negativeFeedback]=1;v[presenceFreq]=0;v[depthFreq]=1;b.set(v);
        for(int n=0;n<rate/2;n++){
            Pair x{.12*std::sin(2*pi*157*n/rate),.09*std::cos(2*pi*440*n/rate)};
            require(a.process(x,2,direct)==b.process(x,2,direct),"neutral power tuning");
        }
    }
    // Depth is independent of the Bass control and Master matching.
    auto resonance=[&](double amount){
        Engine engine;engine.reset(rate);
        Values v=defaults;v[voice]=0;v[master]=0;v[depth]=amount;
        engine.set(v);double power=0;
        for(int n=0;n<rate;n++){
            double x=1.e-6*std::sin(2*pi*105*n/rate);
            double y=engine.process({x,x},2,[](Pair s){return s;})[0];
            if(n>=rate*3/5)power+=y*y;
        }
        return power;
    };
    require(std::abs(db(resonance(1),resonance(0))-8)<.001,"depth 105 Hz");
    Tone os;os.prepare(rate*4);
    Shape p;auto v=defaults;v[master]=1;v[sag]=1;v[powerBias]=.5;p.set(v,rate);
    PowerAmp stage;
    double attack=stage.run(.8,os,p),held=0;
    for(int i=0;i<rate;i++)held=stage.run(.8,os,p);
    for(int i=0;i<rate*3;i++)stage.run(0,os,p);
    double recovered=stage.run(.8,os,p);
    std::printf("sag attack %.5f held %.5f recovered %.5f\n",attack,held,recovered);
    require(held<attack*.75 && recovered>attack*.98,"sag and recovery");
    p.droop=0;
    require(std::abs(stage.run(.8,os,p)+stage.run(-.8,os,p))<1e-12,"symmetric breakup");
    require(stage.run(.8,os,p)<stage.run(.4,os,p)*1.5,"nonlinear compression");
}
