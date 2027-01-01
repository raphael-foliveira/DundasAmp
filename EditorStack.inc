    // Keep the preamp knobs visible while editing the passive network.
    bool showStack=false;
    int hoverChoice=-1;
    float stackProbe=-1;
    static constexpr double stackR[]={100,27,47},stackC[]={250,470,680};
    void stackPanel(Art a){
        a.box(16,314,474,208,panel,edge,14);
        a.line(30,314,476,314,ice,2);
        a.text(L"Tone Stack",32,319,107,33,15,white,true,false);
        const wchar_t* names[]={L"Glass",L"Punch",L"Modern"};
        for(int i=0;i<3;i++){
            bool active=v[midNetwork]<.5 && std::abs(val(slopeR)-stackR[i])<.05 && std::abs(val(trebleCap)-stackC[i])<.5;
            key(a,stackPick,i,236+81*i,320,77,names[i],active);
        }
        a.box(25,357,456,157,back,edge,7);
        double sr=4*controller->displayRate.load();
        ToneMatrix current,standard;
        current.set(v[midNetwork]>.5,val(slopeR),val(trebleCap),v[bass],v[middle],v[treble],sr);
        standard.set(false,47,680,v[bass],v[middle],v[treble],sr);
        StackResponse trace(current,sr),reference(standard,sr);
        auto px=[](double hz){return 60.f+410.f*float(std::log(hz/40)/std::log(300.));};
        auto hz=[](float x){return 40*std::pow(300.,(x-60)/410.);};
        auto py=[](double db){return 396.f-float(std::clamp(db,-18.,6.))*5.333333f;};
        for(int n=-18;n<=6;n+=6){
            float y=py(n);
            a.line(60,y,470,y,n?edge:muted);
            a.text((n>0?L"+":L"")+std::to_wstring(n),27,y-8,30,16,10,dim);
        }
        for(int f:{50,100,200,500,1000,2000,5000,10000}){
            float x=px(f);a.line(x,364,x,492,edge);
            a.text(f<1000?std::to_wstring(f):std::to_wstring(f/1000)+L"k",x-16,493,32,19,10.5f,dim);
        }
        float last=0,prev=0;
        for(int i=0;i<=205;i++){
            float x=60+2*i,y=py(trace.dbAt(hz(x))),base=py(reference.dbAt(hz(x)));
            a.line(x,y,x,492,fade(ice,23),2);
            if(i && i%4<2)a.line(x-2,prev,x,base,dim,1.2f);
            if(i)a.line(x-2,last,x,y,ice,2);
            last=y;prev=base;
        }
        if(stackProbe>=0){
            float x=stackProbe;double freq=hz(x),db=trace.dbAt(freq);
            a.line(x,364,x,492,dim);
            a.dot(x,py(db),3.5f,gold,back);
            float left=x>323?x-143:x+8;
            a.box(left,368,135,21,field,edge,5);
            a.text(num(freq,0)+L" Hz   "+num(db)+L" dB",left,368,135,21,11,white,true);
        }
        a.box(498,314,398,152,panel,edge,14);
        a.line(512,314,882,314,gold,2);
        for(int j=0;j<2;j++){
            int id=j?trebleCap:slopeR;float x=565+126*j;
            a.text(j?L"Treble cap":L"Slope resistor",x-61,323,122,23,13,hover==id?gold:white,true);
            dial(a,x,390,32,id,gold);
            a.text(readout(id),x-60,429,120,26,14,typing==id?white:gold,true);
            zones.push_back({id,-1,{x-61,320,122,140}});
        }
        a.line(754,332,754,449,edge);
        a.text(L"Mid network",760,323,126,23,13,white,true);
        key(a,midNetwork,0,772,359,106,L"Standard",v[midNetwork]<.5);
        key(a,midNetwork,1,772,400,106,L"Loaded",v[midNetwork]>.5);
        a.box(498,474,398,48,panel,edge,11);
        bool ready=ir.frames()!=0;
        a.power(520,498,ready && v[irOn]>.5?mint:muted);
        zones.push_back({ready?int(irOn):int(loadIR),-1,{501,476,39,44}});
        Str name=ready?ir.name:L"Drop a WAV here";
        if(name.size()>23)name=name.substr(0,12)+L"…"+name.substr(name.size()-9);
        a.text(name,542,480,180,36,12.5f,ready?white:dim,true,false);
        zones.push_back({loadIR,-1,{542,480,180,36}});
        key(a,loadIR,-1,727,482,92,ready?L"Replace…":L"Load IR…");
        if(ready)key(a,clearIR,-1,825,482,61,L"Clear");
        else a.text(L"Clear",825,482,61,32,13,muted,true);
    }
