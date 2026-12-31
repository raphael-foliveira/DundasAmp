// Exercise the release binary through its public VST3 interfaces.
#include "Params.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/common/memorystream.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/gui/iplugview.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <cstring>
using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace dundasamp;
void check(bool passed,const char* what){
    if(!passed){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}
}
int wmain(int argc,wchar_t** argv){
    check(argc>=2,"binary path");
    auto lib=LoadLibraryW(argv[1]);check(lib,"module");
    auto init=reinterpret_cast<bool(*)()>(GetProcAddress(lib,"InitDll"));
    auto quit=reinterpret_cast<bool(*)()>(GetProcAddress(lib,"ExitDll"));
    auto factory=reinterpret_cast<IPluginFactory*(*)()>(GetProcAddress(lib,"GetPluginFactory"));
    check(init && quit && factory && init(),"entry points");
    auto f=factory();PClassInfo info{};HostApplication host;
    check(f && f->getClassInfo(0,&info)==kResultOk,"factory");
    IComponent* c=nullptr;IAudioProcessor* audio=nullptr;IEditController* ctl=nullptr;
    check(f->createInstance(info.cid,IComponent::iid,(void**)&c)==kResultOk && c->initialize(&host)==kResultOk,"init");
    check(c->queryInterface(IAudioProcessor::iid,(void**)&audio)==kResultOk &&
          c->queryInterface(IEditController::iid,(void**)&ctl)==kResultOk,"interfaces");
    check(audio->getLatencySamples()==20 && ctl->getParameterCount()==parameterCount,"delay and controls");
    auto view=ctl->createView(ViewType::kEditor);
    HWND parent=CreateWindowExW(0,L"STATIC",L"Host",WS_POPUP,0,0,1040,526,nullptr,nullptr,nullptr,nullptr);
    check(parent && view && view->attached(parent,kPlatformTypeHWND)==kResultOk,"attach");
    auto child=GetWindow(parent,GW_CHILD);check(child,"child");
    auto draw=[&](const wchar_t* path=nullptr){
        SendMessageW(child,WM_TIMER,1,0);
        Gdiplus::Bitmap image(1040,526,PixelFormat32bppRGB);
        {Gdiplus::Graphics g(&image);auto dc=g.GetHDC();
        SendMessageW(child,WM_PRINTCLIENT,WPARAM(dc),PRF_CLIENT);
        g.ReleaseHDC(dc);}
        CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        if(path)check(image.Save(path,&png,nullptr)==Gdiplus::Ok,"image");
    };
    ProcessSetup setup{kRealtime,kSample64,512,48000};
    check(audio->setupProcessing(setup)==kResultOk,"setup");
    c->setActive(true);
    auto run=[&](int length){
        audio->setProcessing(true);
        std::vector<double> out(length*2);
        double left[512]{},right[512]{},l[512],r[512];
        double* inputs[]={left,right};double* outputs[]={l,r};
        AudioBusBuffers in{},dest{};in.numChannels=dest.numChannels=2;
        in.channelBuffers64=inputs;dest.channelBuffers64=outputs;
        ProcessData data{};data.numInputs=data.numOutputs=1;data.inputs=&in;data.outputs=&dest;data.symbolicSampleSize=kSample64;
        for(int i=0;i<length;){
            int n=std::min(509,length-i);
            for(int j=0;j<n;j++)left[j]=right[j]=.17*std::sin((i+j)*.071);
            data.numSamples=n;
            check(audio->process(data)==kResultOk,"process");
            for(int j=0;j<n;j++){out[2*(i+j)]=l[j];out[2*(i+j)+1]=r[j];}
            i+=n;
        }
        return out;
    };
    auto raw=run(24000);draw(argc>2?argv[2]:nullptr);audio->setProcessing(false);
    auto click=[&](int x,int y,WPARAM mods=0){
        SendMessageW(child,WM_LBUTTONDOWN,mods,MAKELPARAM(x,y));
        SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(x,y));draw();
    };
    click(361,36);check(ctl->getParamNormalized(voice)==0,"Clean");
    click(448,36);check(ctl->getParamNormalized(voice)==.5,"Tight");
    SendMessageW(child,WM_LBUTTONDOWN,0,MAKELPARAM(220,194));
    SendMessageW(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(220,174));
    SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(220,174));
    check(ctl->getParamNormalized(drive)>.7,"drag");
    click(220,194,MK_CONTROL);check(ctl->getParamNormalized(drive)==.7,"reset");
    SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(63,419));
    for(char x:std::string("75\r"))SendMessageW(child,WM_CHAR,x,0);
    check(plain(abLow,ctl->getParamNormalized(abLow))==75,"type Hz");click(63,419,MK_CONTROL);
    SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(692,195));
    for(char x:std::string("8.5\r"))SendMessageW(child,WM_CHAR,x,0);
    check(std::abs(plain(presence,ctl->getParamNormalized(presence))-8.5)<.001,"presence");
    click(692,195,MK_CONTROL);check(ctl->getParamNormalized(presence)==.5,"presence reset");
    click(966,35);check(ctl->getParamNormalized(bypass)==1,"power");click(966,35);
    for(int i=0;i<3;i++){
        int x=189+220*i;
        SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,419));
        for(char a:std::string("-7.5\r"))SendMessageW(child,WM_CHAR,a,0);
        check(std::abs(plain(abGain+i,ctl->getParamNormalized(abGain+i))+7.5)<.001,"stage edit");
        click(x,419,MK_CONTROL);
        check(ctl->getParamNormalized(abGain+i)==defaults[abGain+i],"stage reset");
    }
    // Projects saved with previous state layouts have neutral interstage gain.
    for(int version:{1,2}){
        auto state=owned(new MemoryStream);
        state->write(&version,4,nullptr);
        auto v=defaults;v[presence]=.85;
        state->write(v.data(),8*(version==1?presence:abGain),nullptr);
        int empty[5]={};state->write(empty,sizeof(empty),nullptr);
        state->seek(0,IBStream::kIBSeekSet,nullptr);
        ctl->setParamNormalized(abGain,.15);
        check(c->setState(state)==kResultOk && ctl->getParamNormalized(abGain)==defaults[abGain]
              && ctl->getParamNormalized(presence)==(version==1?.5:.85),"previous state");
    }
    ctl->setParamNormalized(presence,.5);
    // A synthetic stereo response spans the direct path and three FFT partitions.
    const auto folder=std::filesystem::temp_directory_path()/(L"DundasAmp-Fixture-"+std::to_wstring(GetCurrentProcessId()));
    check(std::filesystem::create_directory(folder),"unique fixture folder");
    auto path=folder/L"Test impulse.wav";
    {
        std::ofstream wav(path,std::ios::binary);
        const int count=513;
        int header[]={0x46464952,36+8*count,0x45564157,0x20746d66,16,0x20003,48000,384000,0x200008,0x61746164,8*count};
        float data[count*2]{};data[0]=.75;data[1]=.5;data[256]=-.25;data[1025]=.125;
        wav.write((char*)header,sizeof(header));wav.write((char*)data,sizeof(data));
    }
    auto drop=[&](){
        auto name=path.wstring();
        auto mem=GlobalAlloc(GHND,sizeof(DROPFILES)+(name.size()+2)*2);
        auto* d=(DROPFILES*)GlobalLock(mem);d->pFiles=sizeof(DROPFILES);d->fWide=TRUE;
        std::memcpy(d+1,name.c_str(),name.size()*2);
        GlobalUnlock(mem);SendMessageW(child,WM_DROPFILES,WPARAM(mem),0);draw();
    };
    drop();
    auto wet=run(24000);draw(argc>3?argv[3]:nullptr);audio->setProcessing(false);
    for(int j=0;j<24000;j++){
        double l=.75*raw[2*j]-(j>=128?.25*raw[2*(j-128)]:0.);
        double r=.5*raw[2*j+1]+(j>=512?.125*raw[2*(j-512)+1]:0.);
        check(std::abs(l-wet[2*j])<1.e-10 && std::abs(r-wet[2*j+1])<1.e-10,"stereo IR");
    }
    // Capture a second real editor view with redistributed drive and an
    // embedded test IR. Keep the synthetic example independent of user files.
    if(argc>4){
        for(auto edit:{std::pair<int,double>{abGain,-6.},{bcGain,3.},{cdGain,2.},{presence,6.5},{abLow,185.}})
            ctl->setParamNormalized(edit.first,specs[edit.first].norm(edit.second));
        auto original=path;
        path=folder/L"Studio test.wav";
        {
            // Decaying noise burst to illustrate the loader's waveform view.
            std::ofstream wav(path,std::ios::binary);
            const int count=2400;
            int header[]={0x46464952,36+4*count,0x45564157,0x20746d66,16,0x10003,48000,192000,0x200004,0x61746164,4*count};
            wav.write((char*)header,sizeof(header));
            unsigned seed=5;
            for(int i=0;i<count;i++){
                seed=seed*1664525u+1013904223u;
                float x=i==0?.5f:float(.08*std::exp(-i/460.)*((seed>>8)/8388608.-1.));
                wav.write((char*)&x,sizeof(x));
            }
        }
        drop();run(24000);draw(argv[4]);audio->setProcessing(false);
        std::filesystem::remove(path);path=original;drop();
        for(int id:{abGain,bcGain,cdGain,presence,abLow})ctl->setParamNormalized(id,defaults[id]);
    }
    auto saved=owned(new MemoryStream);
    check(c->getState(saved)==kResultOk,"state");std::filesystem::remove(path);
    drop();check(run(24000)==wet,"bad IR leaves current response");audio->setProcessing(false);
    click(839,465);check(run(24000)==raw,"clear");audio->setProcessing(false);
    saved->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(saved)==kResultOk && run(24000)==wet,"embedded recall");audio->setProcessing(false);
    draw();click(696,333);check(run(24000)==raw,"IR bypass");audio->setProcessing(false);
    std::filesystem::remove(folder);
    c->setActive(false);view->removed();view->release();DestroyWindow(parent);
    ctl->release();audio->release();c->terminate();c->release();f->release();quit();FreeLibrary(lib);
    std::puts("Editor, control gestures, IR, clear, invalid input, recall and bypass passed.");
}
