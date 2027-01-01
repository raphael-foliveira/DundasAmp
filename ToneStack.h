// Included inside namespace dundasamp. Same topology as CircuitFit.stack().
// At each parameter change, eliminate the four node voltages (output,
// bass, mid wiper and slope junction) for each unit input/state vector.
// Capacitors use trapezoidal companion models. Storing z*sqrt(C) makes
// the energy metric common to all three circuits during interpolation.
struct ToneMatrix {
    double row[4][4]{};
    void set(int mode,double bassPos,double midPos,double treblePos,double rate){
        // kOhm, mF, Hz. Keep finite contact impedances at the pot stops.
        const bool loaded=mode==2;
        double rb=1000*std::max(.0001,bassPos/(5-4*bassPos));
        double rm=loaded?50:25, m=std::clamp(midPos,.0001,.9999);
        double t=std::clamp(treblePos,.0001,.9999);
        double cb=2*rate*(loaded?22e-6:20e-6);
        double ct=2*rate*(loaded?570e-9:mode==1?500e-9:680e-9);
        double scale=std::sqrt(ct/cb);
        double gt=1/(250*(1-t)+1/ct),gl=1/(250*t),gs=1./47;
        // Eliminate the junction between the bass and middle pots.
        double u=1/rb,v=1/(rm*(1-m)),shunt=loaded?1./47:0;
        double sum=u+v+shunt,gb=u*v/sum,gm=1/(rm*m)+v*shunt/sum;
        double a=gt+.001+gl,d=gl+gb+u*shunt/sum+cb-gl*gl/a;
        double e=gb+gm+cb-gb*gb/d,f=cb+gb*cb/d;
        double h=gs+2*cb-cb*cb/d-f*f/e;
        for(int j=0;j<4;j++){
            double x=j==0,zt=j==1?1/scale:0,zb=j==2,zm=j==3;
            double o=gt*(x-zt)/a,b=(gl*o-cb*zb)/d,w=(gb*b-cb*zm)/e;
            double s=(gs*x+cb*(zb+b+zm)+f*w)/h;
            w+=f*s/e;b+=(gb*w+cb*s)/d;o+=gl*b/a;
            row[0][j]=2*o; // Fixed 6.02 dB recovery after the passive network.
            row[1][j]=(zt+2*gt*(x-zt-o)/ct)*scale;
            row[2][j]=2*(s-b)-zb;
            row[3][j]=2*(s-w)-zm;
        }
    }
};
struct ToneMemory {
    double t=0,b=0,m=0;
    double run(double x,const ToneMatrix& matrix){
        auto dot=[&](const double* r){return r[0]*x+r[1]*t+r[2]*b+r[3]*m;};
        double y=dot(matrix.row[0]),nt=dot(matrix.row[1]),nb=dot(matrix.row[2]);
        m=dot(matrix.row[3]);b=nb;t=nt;
        if(std::abs(t)<1.e-24)t=0;
        if(std::abs(b)<1.e-24)b=0;
        if(std::abs(m)<1.e-24)m=0;
        return y;
    }
};
