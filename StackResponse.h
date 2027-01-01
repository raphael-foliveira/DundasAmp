// Editor only. Derive H(z) from the very same 4x matrix used by the amp.
// The denominator is the characteristic polynomial of its 3x3 state block.
// Convolving it with the first four impulse samples gives the numerator.
#pragma once
namespace dundasamp {
struct StackResponse {
    double den[4]{},num[4]{},rate;
    explicit StackResponse(const ToneMatrix& matrix,double sr):rate(sr){
        auto& r=matrix.row;
        double a=r[1][1],b=r[1][2],c=r[1][3];
        double d=r[2][1],e=r[2][2],f=r[2][3];
        double g=r[3][1],h=r[3][2],i=r[3][3];
        den[0]=1;den[1]=-a-e-i;den[2]=a*e+a*i+e*i-b*d-c*g-f*h;
        den[3]=-a*(e*i-f*h)+b*(d*i-f*g)-c*(d*h-e*g);
        ToneMemory state;
        double impulse[4]{};
        for(int j=0;j<4;j++){
            impulse[j]=state.run(j==0,matrix);
            for(int k=0;k<=j;k++)num[j]+=den[k]*impulse[j-k];
        }
    }
    double dbAt(double hz)const{
        double w=2*pi*hz/rate,co=std::cos(w),si=std::sin(w);
        auto power=[&](const double* polynomial){
            double re=polynomial[3],im=0;
            for(int j=2;j>=0;j--){
                double next=co*re-si*im+polynomial[j];
                im=si*re+co*im;re=next;
            }
            return re*re+im*im;
        };
        return 10*std::log10(std::max(1.e-12,power(num)/std::max(1.e-40,power(den))));
    }
};
}
