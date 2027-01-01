// Exercise the release binary through its public VST3 interfaces.
#include "Params.h"
#include "Presets.h"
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
    HWND parent=CreateWindowExW(0,L"STATIC",L"Host",WS_POPUP,0,0,1040,554,nullptr,nullptr,nullptr,nullptr);
    check(parent && view && view->attached(parent,kPlatformTypeHWND)==kResultOk,"attach");
    auto child=GetWindow(parent,GW_CHILD);check(child,"child");
    auto draw=[&](const wchar_t* path=nullptr){
        SendMessageW(child,WM_TIMER,1,0);
        Gdiplus::Bitmap image(1040,554,PixelFormat32bppRGB);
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
    check(factoryPresets[0].matches(defaults),"Tight rhythm default");
    std::vector<double> previous;
    for(size_t j=0;j<factoryPresets.size();j++){
        auto& preset=factoryPresets[j];
        Values v=defaults;
        // Recall from a different preset. All hidden controls should follow.
        preset.recall([&](int id,double n){
            check(ctl->setParamNormalized(id,n)==kResultOk,"preset parameter");
            v[id]=ctl->getParamNormalized(id);
        });
        check(preset.matches(v),"preset recognition");
        if(j==5 && argc>8)draw(argv[8]);
        if(j==7 && argc>9)draw(argv[9]);
        if(j>=8 && int(j)+6<argc)draw(argv[j+6]);
        auto signal=run(24000);audio->setProcessing(false);
        check(j==0?signal==raw:signal!=raw && signal!=previous,"distinct preset");
        previous=signal;
    }
    factoryPresets[0].recall([&](int id,double n){ctl->setParamNormalized(id,n);});
    draw();
    check(run(24000)==raw,"preset reset");audio->setProcessing(false);
    ctl->setParamNormalized(midNetwork,1);draw();
    check(run(24000)!=raw,"stack sound");audio->setProcessing(false);
    click(265,112,MK_CONTROL);
    check(ctl->getParamNormalized(midNetwork)==defaults[midNetwork],"stack reset");
    click(265,112);
    auto stackIs=[&](double r,double cap,int network){
        return std::abs(plain(slopeR,ctl->getParamNormalized(slopeR))-r)<.01 &&
               std::abs(plain(trebleCap,ctl->getParamNormalized(trebleCap))-cap)<.01 &&
               ctl->getParamNormalized(midNetwork)==network;
    };
    click(274,335);check(stackIs(100,250,0) && ctl->getParamNormalized(bass)==defaults[bass],"Glass");
    if(argc>12)draw(argv[12]);
    SendMessageW(child,WM_MOUSEMOVE,0,MAKELPARAM(274,335));draw();
    SendMessageW(child,WM_MOUSEMOVE,0,MAKELPARAM(242,429));draw();
    SendMessageW(child,WM_MOUSELEAVE,0,0);
    click(355,335);check(stackIs(27,470,0),"Punch");
    click(436,335);check(stackIs(47,680,0),"Modern");
    click(823,416);check(stackIs(47,680,1),"Loaded");
    SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(565,390));
    for(char ch:std::string("82.5\r"))SendMessageW(child,WM_CHAR,ch,0);
    check(stackIs(82.5,680,1),"slope entry");
    auto tunedStack=owned(new MemoryStream);
    check(c->getState(tunedStack)==kResultOk,"save custom stack");
    click(265,112,MK_CONTROL);
    tunedStack->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(tunedStack)==kResultOk && stackIs(82.5,680,1),"restore custom stack");
    click(265,112);click(265,112,MK_CONTROL);
    check(stackIs(47,680,0),"stack restore");
    click(391,112);
    click(170,190);click(320,213);click(511,193);click(630,214);click(821,192);
    for(int j=0;j<5;j++){
        int k=slot(postStage,j);
        check(ctl->getParamNormalized(k)==1 && plain(k+1,ctl->getParamNormalized(k+1))==
              (j==0?LowShelf:j==4?HighShelf:Bell),"post placement");
    }
    if(argc>10)draw(argv[10]);
    auto postSound=run(24000);audio->setProcessing(false);check(postSound!=raw,"post sound");
    auto postState=owned(new MemoryStream);c->getState(postState);
    click(38,102);
    check(run(24000)==raw,"post bypass");audio->setProcessing(false);
    click(798,102);
    postState->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(postState)==kResultOk && run(24000)==postSound,"post recall");audio->setProcessing(false);
    draw();click(798,102);click(855,102);
    check(run(24000)==raw,"post reset");audio->setProcessing(false);
    click(730,36); // Bias
    if(argc>7)draw(argv[7]);
    for(int id=biasA;id<=powerBias;id++)ctl->setParamNormalized(id,.28);
    draw();click(115,190);
    for(int id=biasA;id<=powerBias;id++)check(ctl->getParamNormalized(id)==.28,"hint leaves bias untouched");
    check(run(24000)!=raw,"bias affects audio");audio->setProcessing(false);
    click(115,233);
    for(int id=biasA;id<=powerBias;id++)check(ctl->getParamNormalized(id)==defaults[id],"factory bias");
    check(run(24000)==raw,"original voicing");audio->setProcessing(false);
    for(int j=0;j<5;j++){
        int x=262+132*j,id=biasA+j;
        SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,171));
        for(char a:std::string("-32.5\r"))SendMessageW(child,WM_CHAR,a,0);
        check(std::abs(plain(id,ctl->getParamNormalized(id))+32.5)<.001,"signed bias entry");
        click(x,171,MK_CONTROL);check(ctl->getParamNormalized(id)==defaults[id],"bias ctrl reset");
    }
    ctl->setParamNormalized(biasA,.28);draw();
    click(110,333);click(855,102);click(115,233);
    check(ctl->getParamNormalized(biasA)==defaults[biasA],"return from graph to bias");
    click(730,36); // Amp
    click(110,333);
    auto point=[&](int x,int y,int n,int type){
        click(x,y);
        int b=slot(0,n);
        check(ctl->getParamNormalized(b)==1 && plain(b+bandKind,ctl->getParamNormalized(b+bandKind))==type,"placement");
        check(std::abs(plain(b+bandQ,ctl->getParamNormalized(b+bandQ))-initialQ(type))<1.e-7,"default Q");
        check(plain(b+bandSlope,ctl->getParamNormalized(b+bandSlope))==1,"default slope");
    };
    point(132,170,0,LowShelf);point(196,240,1,HighPass);
    point(364,228,2,Bell);point(557,201,3,Bell);
    point(814,189,4,HighShelf);point(852,243,5,LowPass);
    check(placement(100,true)==Bell && placement(10000,false)==Bell,"threshold inclusivity");
    click(410,180);check(ctl->getParamNormalized(slot(0,5))==1,"full graph");
    SendMessageW(child,WM_RBUTTONDOWN,0,MAKELPARAM(364,228));draw();
    check(ctl->getParamNormalized(slot(0,2))==0,"right click");
    point(447,167,2,Bell);
    click(777+21,102);
    check(run(24000)==raw,"graph reset");audio->setProcessing(false);
    SendMessageW(child,WM_LBUTTONDOWN,0,MAKELPARAM(110,156));
    SendMessageW(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(467,186));
    SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(467,186));draw();
    check(plain(slot(0,0)+bandKind,ctl->getParamNormalized(slot(0,0)+bandKind))==LowShelf,"drag preserves shape");
    click(799,102);click(310,333);
    click(161,230);click(324,218);click(505,172);click(704,190);
    check(ctl->getParamNormalized(slot(1,3))==1 && ctl->getParamNormalized(slot(0,0))==0,"stage selection");
    if(argc>6)draw(argv[6]);
    auto graphAudio=run(24000);audio->setProcessing(false);check(graphAudio!=raw,"audible EQ");
    auto eqState=owned(new MemoryStream);c->getState(eqState);
    click(798,102);check(run(24000)==raw,"reset just one EQ");audio->setProcessing(false);
    eqState->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(eqState)==kResultOk && run(24000)==graphAudio,"graph save and restore");
    audio->setProcessing(false);draw();click(798,102);click(855,102);
    click(664,35);click(120,201);
    check(ctl->getParamNormalized(pedalOn)==1 && plain(pedalFreq,ctl->getParamNormalized(pedalFreq))==850,"mid boost");
    auto driven=run(24000);audio->setProcessing(false);
    check(driven!=raw,"active pedal");
    if(argc>5)draw(argv[5]);
    click(120,160);check(run(24000)==raw,"pedal bypass");audio->setProcessing(false);
    click(120,160);click(664,35);check(run(24000)==driven,"close keeps pedal active");audio->setProcessing(false);
    click(664,35);click(120,241);
    for(int id=pedalOn;id<parameterCount;id++)check(ctl->getParamNormalized(id)==defaults[id],"pedal reset");
    click(664,35);
    click(361,36);check(ctl->getParamNormalized(voice)==0,"Clean");
    click(448,36);check(ctl->getParamNormalized(voice)==1,"Crunch");
    click(538,36);check(ctl->getParamNormalized(voice)==.5,"High Gain");
    for(auto id:{inputLow,inputHigh}){
        int x=id==inputLow?50:114;
        SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,419));
        for(char key:std::string(id==inputLow?"70\r":"8000\r"))SendMessageW(child,WM_CHAR,key,0);
        check(std::abs(plain(id,ctl->getParamNormalized(id))-(id==inputLow?70:8000))<.001,"input cuts");
        click(x,419,MK_CONTROL);check(ctl->getParamNormalized(id)==0,"input cut off");
    }
    SendMessageW(child,WM_LBUTTONDOWN,0,MAKELPARAM(165,198));
    SendMessageW(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(165,178));
    SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(165,178));
    check(ctl->getParamNormalized(drive)>.7,"drag");
    click(165,198,MK_CONTROL);check(ctl->getParamNormalized(drive)==.7,"reset");
    SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(188,419));
    for(char x:std::string("75\r"))SendMessageW(child,WM_CHAR,x,0);
    check(plain(abLow,ctl->getParamNormalized(abLow))==75,"type Hz");click(188,419,MK_CONTROL);
    SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(733,198));
    for(char x:std::string("8.5\r"))SendMessageW(child,WM_CHAR,x,0);
    check(std::abs(plain(presence,ctl->getParamNormalized(presence))-8.5)<.001,"presence");
    click(733,198,MK_CONTROL);check(ctl->getParamNormalized(presence)==.5,"presence reset");
    for(int i=0;i<3;i++){
        int x=493+80*i;
        SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,198));
        for(char a:std::string("8.5\r"))SendMessageW(child,WM_CHAR,a,0);
        check(std::abs(plain(master+i,ctl->getParamNormalized(master+i))-8.5)<.001,"power control");
        click(x,198,MK_CONTROL);check(ctl->getParamNormalized(master+i)==defaults[master+i],"power reset");
    }
    click(718,112);
    if(argc>11)draw(argv[11]);
    constexpr int controls[]={negativeFeedback,depthFreq,presenceFreq};
    const char* inputText[]={"8.5\r","82\r","4.8k\r"};
    constexpr double expected[]={8.5,82,4800};
    for(int j=0;j<3;j++){
        int x=115+129*j,id=controls[j];
        SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,198));
        for(char a:std::string(inputText[j]))SendMessageW(child,WM_CHAR,a,0);
        check(std::abs(plain(id,ctl->getParamNormalized(id))-expected[j])<.001,"power tuning entry");
    }
    auto tuned=owned(new MemoryStream);c->getState(tuned);
    for(int j=0;j<3;j++)click(115+129*j,198,MK_CONTROL);
    for(int id:controls)check(ctl->getParamNormalized(id)==defaults[id],"power tuning reset");
    tuned->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(tuned)==kResultOk,"tuning load");
    for(int j=0;j<3;j++){
        int id=controls[j];
        check(std::abs(plain(id,ctl->getParamNormalized(id))-expected[j])<.001,"tuning state");
        ctl->setParamNormalized(id,defaults[id]);
    }
    draw();click(718,112);click(391,112);click(855,102);
    click(966,35);check(ctl->getParamNormalized(bypass)==1,"power");click(966,35);
    for(int i=0;i<3;i++){
        int x=308+192*i;
        SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,419));
        for(char a:std::string("-7.5\r"))SendMessageW(child,WM_CHAR,a,0);
        check(std::abs(plain(abGain+i,ctl->getParamNormalized(abGain+i))+7.5)<.001,"stage edit");
        click(x,419,MK_CONTROL);
        check(ctl->getParamNormalized(abGain+i)==defaults[abGain+i],"stage reset");
    }
    for(int i=0;i<8;i++){
        int x=i<2?50+i*64:188+(i/2-1)*192+(i%2)*60;
        click(x,494);check(ctl->getParamNormalized(inputLowSlope+i)==1,"slope on");
        click(x,494);check(ctl->getParamNormalized(inputLowSlope+i)==0,"slope off");
    }
    // Projects saved with previous state layouts have neutral interstage gain.
    for(int version:{1,2,3,4,5,6,7,8,9})for(double oldVoice:{0.,.5,1.}){
        auto state=owned(new MemoryStream);
        state->write(&version,4,nullptr);
        auto v=defaults;v[presence]=.85;v[voice]=oldVoice;v[abGain]=.15;v[midNetwork]=oldVoice;
        state->write(v.data(),8*(version==1?presence:version==2?abGain:version==3?inputLow:version==4?eqBypass:version==5?master:version==6?biasA:version==7?midNetwork:version==8?negativeFeedback:slopeR),nullptr);
        int empty[5]={};state->write(empty,sizeof(empty),nullptr);
        state->seek(0,IBStream::kIBSeekSet,nullptr);
        ctl->setParamNormalized(inputLow,.6);ctl->setParamNormalized(inputHigh,.8);
        for(int id=biasA;id<=powerBias;id++)ctl->setParamNormalized(id,.9);
        check(c->setState(state)==kResultOk && ctl->getParamNormalized(abGain)==(version>=3?.15:defaults[abGain])
              && ctl->getParamNormalized(voice)==(version<4 && oldVoice==1.?.5:oldVoice)
              && ctl->getParamNormalized(bypass)==(version<4 && oldVoice==1.?1.:0.)
              && ctl->getParamNormalized(inputLow)==0 && ctl->getParamNormalized(inputHigh)==0
              && ctl->getParamNormalized(presence)==(version==1?.5:.85),"previous state");
        check(ctl->getParamNormalized(master)==(version<6?0.:v[master]),"legacy master");
        check(ctl->getParamNormalized(powerBias)==(version<7?.5:v[powerBias]),"legacy power bias");
        check(stackIs(47,version<8 || oldVoice==0?680:oldVoice==.5?500:570,version>=8 && oldVoice==1) && !ctl->getParamNormalized(postBandStart),"legacy tone");
        for(int id=biasA;id<=biasD;id++)check(ctl->getParamNormalized(id)==defaults[id],"legacy preamp bias");
    }
    for(int i=0;i<parameterCount;i++)ctl->setParamNormalized(i,defaults[i]);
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
    if(argc>13){click(265,112);click(274,335);draw(argv[13]);click(265,112);click(265,112,MK_CONTROL);}
    // Capture a second real editor view with redistributed drive and an
    // embedded test IR. Keep the synthetic example independent of user files.
    if(argc>4){
        for(auto edit:{std::pair<int,double>{abGain,-6.},{bcGain,3.},{cdGain,2.},{presence,6.5},{abLow,185.},{voice,2.},{inputLow,90.},{inputHigh,8500.},{inputLowSlope,1.},{bcHighSlope,1.},{master,8.},{sag,6.},{depth,3.}})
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
        drop();auto custom=run(24000);draw(argv[4]);audio->setProcessing(false);
        check(custom!=wet,"custom tone");
        std::filesystem::remove(path);path=original;drop();
        for(int id:{abGain,bcGain,cdGain,presence,abLow,inputLow,inputHigh,voice,inputLowSlope,bcHighSlope,master,sag,depth})ctl->setParamNormalized(id,defaults[id]);
    }
    auto current=owned(new MemoryStream);
    for(int id:{voice,inputLow,inputHigh,bcLowSlope,pedalDrive,master,sag,depth,biasA,biasB,biasC,biasD,powerBias})ctl->setParamNormalized(id,(id==voice || id==bcLowSlope)?1.:.4);
    check(c->getState(current)==kResultOk,"save Crunch");
    for(int id:{voice,inputLow,inputHigh,bcLowSlope,pedalDrive,master,sag,depth,biasA,biasB,biasC,biasD,powerBias})ctl->setParamNormalized(id,defaults[id]);
    current->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(current)==kResultOk && ctl->getParamNormalized(voice)==1.
        && ctl->getParamNormalized(inputLow)==.4 && ctl->getParamNormalized(inputHigh)==.4 && ctl->getParamNormalized(bcLowSlope)==1.
        && ctl->getParamNormalized(pedalDrive)==.4 && ctl->getParamNormalized(master)==.4 && ctl->getParamNormalized(depth)==.4,"restore Crunch");
    for(int id=biasA;id<=powerBias;id++)check(ctl->getParamNormalized(id)==.4,"bias recall");
    for(int id:{voice,inputLow,inputHigh,bcLowSlope,pedalDrive,master,sag,depth,biasA,biasB,biasC,biasD,powerBias})ctl->setParamNormalized(id,defaults[id]);
    // Explicit zero values in a full layout must survive a new factory default.
    auto oldZero=owned(new MemoryStream);
    ctl->setParamNormalized(master,0);ctl->setParamNormalized(powerBias,.5);
    check(c->getState(oldZero)==kResultOk,"save original settings");
    ctl->setParamNormalized(master,defaults[master]);ctl->setParamNormalized(powerBias,defaults[powerBias]);
    oldZero->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(oldZero)==kResultOk && ctl->getParamNormalized(master)==0
          && ctl->getParamNormalized(powerBias)==.5,"preserve explicit zero power settings");
    ctl->setParamNormalized(master,defaults[master]);ctl->setParamNormalized(powerBias,defaults[powerBias]);
    auto saved=owned(new MemoryStream);
    check(c->getState(saved)==kResultOk,"state");std::filesystem::remove(path);
    drop();check(run(24000)==wet,"bad IR leaves current response");audio->setProcessing(false);
    click(856,490);check(run(24000)==raw,"clear");audio->setProcessing(false);
    saved->seek(0,IBStream::kIBSeekSet,nullptr);
    check(c->setState(saved)==kResultOk && run(24000)==wet,"embedded recall");audio->setProcessing(false);
    draw();click(750,333);check(run(24000)==raw,"IR bypass");audio->setProcessing(false);
    std::filesystem::remove(folder);
    c->setActive(false);view->removed();view->release();DestroyWindow(parent);
    ctl->release();audio->release();c->terminate();c->release();f->release();quit();FreeLibrary(lib);
    std::puts("Editor, control gestures, IR, clear, invalid input, recall and bypass passed.");
}
