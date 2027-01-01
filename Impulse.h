#pragma once
#include "Dsp.h"
#include <complex>
#include <filesystem>
#include <fstream>
#include <cstring>
#include <memory>
#include <atomic>
#include <cstdint>
#if !defined(DUNDASAMP_FORCE_SCALAR_IR) && (defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2))
#include <emmintrin.h>
#define DUNDASAMP_IR_SSE2 1
#endif

namespace dundasamp {
constexpr int maxTaps=32768;
inline int limitIR(double rate){return std::min(maxTaps,int(rate*.25));}
struct IR {
    std::wstring name;
    int rate=0,channels=0;
    bool truncated=false;
    std::vector<float> samples; // Interleaved source, saved in the project.
    int frames() const {return channels?int(samples.size())/channels:0;}
    bool valid() const {
        if(channels!=1 && channels!=2)return false;
        if(rate<8000 || rate>384000 || frames()<1 || frames()>limitIR(rate))return false;
        bool nonzero=false;
        for(float x:samples){if(!(std::abs(x)<=16))return false;nonzero|=x!=0;}
        return nonzero;
    }
    // Windows x64 RIFF reader. Bound allocation even for oversized data chunks.
    bool read(const std::filesystem::path& path){
        std::ifstream f(path,std::ios::binary);
        char h[12];
        if(!f.read(h,12)||std::memcmp(h,"RIFF",4)||std::memcmp(h+8,"WAVE",4))return false;
        unsigned char fmt[40]{};
        uint32_t count=0;int64_t data=0;
        for(int i=0;i<1024;i++){
            uint32_t n;
            if(!f.read(h,4)||!f.read((char*)&n,4))break;
            auto start=int64_t(f.tellg());
            if(!std::memcmp(h,"fmt ",4)){
                if(n<16 || !f.read((char*)fmt,std::min(n,40u)))return false;
                channels=fmt[2]+256*fmt[3];std::memcpy(&rate,fmt+4,4);
                if(fmt[0]==254 && n<40)return false;
            }else if(!std::memcmp(h,"data",4)){count=n;data=start;}
            if(data && channels)break;
            f.seekg(start+n+(n&1));
        }
        if(!data || rate<8000 || rate>384000 || (channels!=1 && channels!=2))return false;
        int type=fmt[0]+256*fmt[1],bits=fmt[14]+256*fmt[15];
        if(type==65534)type=fmt[24]+256*fmt[25];
        if(!(type==1 && (bits==16||bits==24||bits==32)) && !(type==3 && (bits==32||bits==64)))return false;
        int stride=bits/8,align=stride*channels;
        if(fmt[12]+256*fmt[13]!=align || count%align)return false;
        int n=int(count/align);
        truncated=n>limitIR(rate);
        n=std::min(n,limitIR(rate));
        std::vector<unsigned char> bytes(n*align);
        f.seekg(data);
        if(!n || !f.read((char*)bytes.data(),bytes.size()))return false;
        samples.resize(n*channels);
        for(int i=0;i<n*channels;i++){
            const auto* p=bytes.data()+i*stride;
            if(type==1){
                int32_t x=0;std::memcpy(reinterpret_cast<char*>(&x)+4-stride,p,stride);
                samples[i]=float(x/2147483648.);
            }else if(bits==32)std::memcpy(&samples[i],p,4);
            else{double x;std::memcpy(&x,p,8);samples[i]=float(x);}
        }
        name=path.filename().wstring().substr(0,255);
        return valid();
    }
    std::vector<double> resample(int ch,double hz)const{
        const double ratio=rate/hz;
        int n=std::min(limitIR(hz),int(std::ceil(frames()/ratio)));
        std::vector<double> out(n);
        auto tap=[&](int i){return double(samples[i*channels+std::min(ch,channels-1)]);};
        if(ratio==1){for(int i=0;i<n;i++)out[i]=tap(i);return out;}
        // Windowed sinc with an area correction for convolution coefficients.
        const double cutoff=std::min(1.,1./ratio);
        for(int i=0;i<n;i++){
            const double u=i*ratio;
            for(int j=std::max(0,int(u)-15);j<std::min(frames(),int(u)+17);j++){
                double d=u-j,a=pi*d*cutoff;
                double s=std::abs(a)<1.e-9?1:std::sin(a)/a;
                out[i]+=tap(j)*s*(.5+.5*std::cos(pi*d/16))*cutoff*ratio;
            }
        }
        return out;
    }
};

// Direct first 128 taps, then frequency-domain delay line. Each FFT block
// computes exactly the next 128 tail samples, with no lookahead or extra PDC.
struct FIR {
    static constexpr int B=128,N=2*B;
    using Complex=std::complex<double>;
    using Block=std::array<Complex,N>;
    std::array<Complex,B> w{};
    std::vector<Block> kernel,history;
    std::array<double,B> head{},tail{},carry{};
    std::array<double,N> ring{};
    int index=0,pos=0,length=0;
    void fft(Block& a,bool inverse)const{
        for(int i=1,j=0;i<N;++i){
            int bit=N>>1;
            for(;j&bit;bit>>=1)j^=bit;
            j^=bit;if(i<j)std::swap(a[i],a[j]);
        }
        for(int step=1;step<N;step*=2){
            for(int i=0;i<N;i+=2*step)for(int j=0;j<step;j++){
                auto z=w[j*B/step];
                auto v=a[i+j+step]*(inverse?std::conj(z):z);
                auto u=a[i+j];a[i+j]=u+v;a[i+j+step]=u-v;
            }
        }
    }
    void prepare(const std::vector<double>& taps){
        for(int i=0;i<B;++i)w[i]=std::polar(1.,-pi*i/B);
        length=std::min(B,int(taps.size()));
        std::copy_n(taps.begin(),length,head.begin());
        int count=(int(taps.size())-1)/B;
        kernel.resize(count);history.resize(count);
        for(int i=0;i<count;i++){
            int off=B*(i+1);
            std::copy_n(taps.begin()+off,std::min(B,int(taps.size())-off),kernel[i].begin());
            fft(kernel[i],false);
        }
    }
    void reset(){
        for(auto& h:history)h.fill({});
        index=pos=0;ring.fill(0);carry.fill(0);tail.fill(0);
    }
    // Complex doubles expose their real/imaginary components in consecutive
    // doubles (the standard's array-oriented access guarantee). Preserve the
    // original partition and addition order; only evaluate the two components
    // together. Inputs to this convolution are finite and bounded.
    static void accumulate(Block& sum,const Block& part,const Block& input){
#if defined(DUNDASAMP_IR_SSE2)
        const auto sign=_mm_set_pd(0.,-0.);
        for(int j=0;j<N;j++){
            const auto a=_mm_loadu_pd(reinterpret_cast<const double*>(&part[j]));
            const auto b=_mm_loadu_pd(reinterpret_cast<const double*>(&input[j]));
            const auto real=_mm_mul_pd(_mm_unpacklo_pd(a,a),b);
            const auto imag=_mm_mul_pd(_mm_unpackhi_pd(a,a),_mm_shuffle_pd(b,b,1));
            const auto product=_mm_add_pd(real,_mm_xor_pd(imag,sign));
            auto* dst=reinterpret_cast<double*>(&sum[j]);
            _mm_storeu_pd(dst,_mm_add_pd(_mm_loadu_pd(dst),product));
        }
#else
        for(int j=0;j<N;j++)sum[j]+=part[j]*input[j];
#endif
    }
    void next(){
        auto& h=history[index];
        for(int j=0;j<B;j++){h[j]=ring[B-1-j];h[B+j]=0;}
        fft(h,false);
        Block sum{};
        int k=index;
        for(const auto& part:kernel){
            accumulate(sum,part,history[k]);
            if(--k<0)k=int(history.size())-1;
        }
        fft(sum,true);
        for(int j=0;j<B;j++){
            tail[j]=sum[j].real()/N+carry[j];carry[j]=sum[B+j].real()/N;
        }
        if(++index==int(history.size()))index=0;
    }
    double process(double x){
        const int j=B-1-pos;
        ring[j]=ring[j+B]=x;
        double y=tail[pos];
        for(int i=0;i<length;i++)y+=ring[j+i]*head[i];
        if(++pos==B){pos=0;if(!kernel.empty())next();}
        return y;
    }
};
struct Bank {
    FIR filter[2];
    bool loaded=false;
    Bank* next=nullptr;
    Bank(const IR& ir,double rate){
        loaded=ir.frames()>0;
        if(loaded)for(int c=0;c<2;c++)filter[c].prepare(ir.resample(c,rate));
    }
    Pair process(Pair x){
        if(loaded)for(int c=0;c<2;c++)x[c]=filter[c].process(x[c]);
        return x;
    }
};
// Control thread builds and frees banks. Audio takes ownership at a block
// boundary, fades over 8 ms, then returns the old bank for later collection.
struct Exchange {
    std::atomic<Bank*> pending{nullptr},retired{nullptr};
    Bank *current=nullptr,*old=nullptr;
    bool fade=false,started=false;
    double blend=1,inc=.0025;
    ~Exchange(){delete current;delete old;delete pending.exchange(nullptr);collect();}
    void collect(){
        auto* p=retired.exchange(nullptr);
        while(p){auto* n=p->next;delete p;p=n;}
    }
    void post(const IR& ir,double hz){
        delete pending.exchange(new Bank(ir,hz));collect();
    }
    void retire(Bank* p){
        if(!p)return;
        p->next=retired.load();
        while(!retired.compare_exchange_weak(p->next,p)){}
    }
    void reset(double hz){
        retire(old);old=nullptr;fade=started=false;inc=1/(.008*hz);
        if(current)for(auto& f:current->filter)f.reset();
    }
    void begin(){
        if(!fade)if(auto* next=pending.exchange(nullptr)){
            old=current;current=next;fade=started;blend=0;
            if(!fade){retire(old);old=nullptr;}
        }
        started=true;
    }
    Pair process(Pair x){
        Pair y=current?current->process(x):x;
        if(fade){
            Pair prior=old?old->process(x):x;
            blend=std::min(1.,blend+inc);
            for(int i=0;i<2;i++)y[i]=prior[i]+blend*(y[i]-prior[i]);
            if(blend>=1){retire(old);old=nullptr;fade=false;}
        }
        return y;
    }
};
}
