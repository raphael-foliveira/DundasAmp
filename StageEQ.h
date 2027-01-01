#pragma once
// Included in namespace dundasamp by Dsp.h. State-variable implementation
// of the DundaStrip Graphic transfer functions at the amp's internal rate.
// Weights are relative to the direct path. Zero weights are an exact wire.
struct Section {
    double k=.01,d=1,lp=0,bp=0,hp=0,first=0,direct=0;
    void tune(double g,double damping){k=g/(1+g);d=damping;}
    bool active()const{return lp||bp||hp||first||direct;}
    template<class Smooth> void move(const Section& s,Smooth& chase){
        chase(k,s.k);chase(d,s.d);chase(lp,s.lp);chase(bp,s.bp);
        chase(hp,s.hp);chase(first,s.first);chase(direct,s.direct);
    }
    // Squared magnitude of the bilinear section for the editor.
    double magnitude(double w)const{
        double r=w*(1-k)/k,r2=r*r;
        if(first)return (1+direct+first)*(1+direct+first)/(1+r2)
                      +(1+direct)*(1+direct)*r2/(1+r2);
        double a=1+lp-(1+hp)*r2,b=(d+bp)*r;
        return (a*a+b*b)/((1-r2)*(1-r2)+d*d*r2);
    }
};
struct StageEQ {
    Section c[12]{};
    unsigned mask=0;
    void set(const Values& v,int stage,double rate,bool preview=false){
        mask=0;
        for(int j=0;j<6;j++){
            int id=slot(stage,j);
            auto p=[&](int field){return plain(id+field,v[id+field]);};
            Section &extra=c[2*j],&main=c[2*j+1];
            extra={};main={};
            if(p(bandOn)<.5||(!preview && v[eqSwitch(stage)]>.5))continue;
            int type=int(p(bandKind)),order=1+int(p(bandSlope));
            double g=std::tan(pi*std::min(.47,p(bandHz)/rate)),q=p(bandQ);
            if(isPass(type)){
                bool hp=type==HighPass;
                auto pair=[&](Section& a,double d){
                    a.tune(g,d);a.lp=hp?-1:0;a.hp=hp?0:-1;a.bp=-d;
                };
                if(order%2){extra.tune(g,1);extra.first=hp?-1:1;extra.direct=hp?0:-1;}
                if(order==4)pair(extra,1.8477590650225735);
                if(order>1)pair(main,(order==2?1.:order==3?smoothQ:.7653668647301796*smoothQ)/q);
            }else if(p(bandDb)!=0){
                double a=std::sqrt(gain(p(bandDb)));
                if(type==Bell){
                    main.tune(g,1/(a*q));main.bp=(a-1/a)/q;
                }else{
                    main.tune(g*(type==LowShelf?1/std::sqrt(a):std::sqrt(a)),1/q);
                    main.bp=(a-1)/q;
                    (type==LowShelf?main.lp:main.hp)=a*a-1;
                }
            }
            if(extra.active())mask|=1u<<(2*j);
            if(main.active())mask|=2u<<(2*j);
        }
    }
    template<class Smooth> void advance(const StageEQ& target,Smooth& chase){
        unsigned next=0;
        for(int i=0;i<12;i++){
            if(!(mask&(1u<<i))){
                c[i].k=target.c[i].k;c[i].d=target.c[i].d;
            }
            // Bypass by fading weights while retaining the old pole locations.
            auto goal=target.c[i];
            if(!goal.active()){goal.k=c[i].k;goal.d=c[i].d;}
            c[i].move(goal,chase);
            if(c[i].active())next|=1u<<i;
        }
        mask=next;
    }
};
struct SectionState {
    double s1=0,s2=0;
    OnePole one;
    double run(double x,const Section& a){
        double k=a.k,h=1-k,den=h*h+a.d*k*h+k*k;
        double bp=(h*h*s1+k*h*(x-s2))/den;
        double lp=s2+(k*h*s1+k*k*(x-s2))/den;
        s1=2*bp-s1;s2=2*lp-s2;
        if(std::abs(s1)<1.e-24)s1=0;
        if(std::abs(s2)<1.e-24)s2=0;
        double hp=x-a.d*bp-lp;
        return x+x*a.direct+a.first*one.low(x,k)+a.lp*lp+a.bp*bp+a.hp*hp;
    }
};
struct StageState {
    SectionState state[12];
    unsigned previous=0;
    double run(double x,const StageEQ& eq){
        if(!eq.mask){previous=0;return x;}
        for(int i=0;i<12;i++)if(eq.mask&(1u<<i)){
            if(!(previous&(1u<<i)))state[i]={};
            x=state[i].run(x,eq.c[i]);
        }
        previous=eq.mask;
        return x;
    }
};
