    // Main faceplate graph. One selection per stage, all five EQs process independently.
    int graph=-1,selection[postStage+1]{},pointX=-1,pointY=-1,axis=0;
    float prevX=0,prevY=0,probe=-1,probeY=0;
    bool justPlaced=false,altPending=false,altCtrl=false;
    static constexpr float gx=62,gw=804,gy=201,gh=136;
    double val(int id)const{return plain(id,v[id]);}
    int selectedBase()const{return slot(graph,selection[graph]);}
    int typeOf(int base)const{return int(val(base+bandKind));}
    bool hasQ(int base)const{return !isPass(typeOf(base))||v[base+bandSlope]>0;}
    static float nodeX(double f){return gx+gw*float(std::log10(f/20.)/3.);}
    static double nodeHz(float x){return 20*std::pow(1000.,std::clamp(double(x-gx)/gw,0.,1.));}
    static float nodeY(double db){return gy-gh*float(std::clamp(db,-24.,24.))/48;}
    static double nodeDb(float y){return std::clamp(double(gy-y)*48/gh,-24.,24.);}
    static const wchar_t* shapeName(int n){
        static const wchar_t* names[]={L"Bell",L"High-pass",L"Low shelf",L"Low-pass",L"High shelf"};
        return names[n];
    }
    int addShape(float x,float y)const{return placement(nodeHz(x),y>gy);}
    double pointDb(int b)const{
        if(!isPass(typeOf(b)))return val(b+bandDb);
        return 20*std::log10(hasQ(b)?val(b+bandQ):smoothQ);
    }
    double adjustField(int id,double n,double delta)const{
        if(eqField(id)==bandHz || eqField(id)==bandQ){
            auto& s=specs[id];return s.norm(s.plain(n)*std::pow(s.high/s.low,delta));
        }
        return std::clamp(n+delta,0.,1.);
    }
    void setReal(int id,double n){change(id,specs[id].norm(n));}
    void setKind(int base,int type){
        if(std::abs(val(base+bandQ)-initialQ(typeOf(base)))<1.e-7)setReal(base+bandQ,initialQ(type));
        setReal(base+bandKind,type);
    }
    void openGraph(int stage){
        graph=stage;probe=-1;hover=-1;dirty=true;justPlaced=false;
        InvalidateRect(window,nullptr,FALSE);
    }
    void vertical(int id){
        if(pointY==id)return;
        if(pointY>=0 && pointY!=pointX)controller->endEdit(pointY);
        pointY=id;
        if(pointY>=0 && pointY!=pointX)controller->beginEdit(pointY);
    }
    void endPoint(){
        if(pointX<0)return;
        vertical(-1);controller->endEdit(pointX);pointX=-1;
        if(altPending && graph>=0){
            int b=selectedBase();
            if(altCtrl)setKind(b,(typeOf(b)+1)%5);else change(b,0);
        }
        altPending=false;
    }
    void movePoint(float x,float y,WPARAM keys){
        double speed=keys&MK_SHIFT?.15:1.,dx=(x-prevX)*speed,dy=(prevY-y)*speed;
        if(!(GetKeyState(VK_MENU)&0x8000)){axis=0;altPending=false;}
        else if(!axis && (dx||dy)){
            if(altPending && std::hypot(x-prevX,y-prevY)<3)return;
            axis=std::abs(dx)>std::abs(dy)?1:2;altPending=false;
        }
        prevX=x;prevY=y;
        if(pointX>=bandStart){
            int b=pointX-bandHz;
            bool pass=isPass(typeOf(b));
            vertical(!hasQ(b)?-1:b+((keys&MK_CONTROL)||pass?bandQ:bandDb));
            if(axis!=1 && dy && pointY>=0){
                double d=dy/gh;
                if(pointY==b+bandQ){
                    double ratio=pass?std::pow(10.,d*48/20):std::pow(48.,d);
                    apply(pointY,specs[pointY].norm(val(pointY)*ratio));
                }else apply(pointY,v[pointY]+d);
            }
        }else if(pointY>=0 && axis!=1)apply(pointY,v[pointY]+dy/gh*2);
        if(axis!=2 && dx && pointX!=pedalBass && pointX!=pedalTop)
            apply(pointX,specs[pointX].norm(val(pointX)*std::pow(1000.,dx/gw)));
    }
    bool graphWheel(Zone z,WPARAM w){
        if(z.id!=graphPoint && z.id!=orderMenu)return false;
        if(z.choice>=6)return false;
        if(z.id==graphPoint)selection[graph]=z.choice;
        int b=selectedBase();
        double n=GET_WHEEL_DELTA_WPARAM(w)/120.,delta=n*((w&MK_SHIFT)?.003:.02);
        if(z.id==orderMenu)setReal(b+bandSlope,val(b+bandSlope)+(n>0?1:-1));
        else if(hasQ(b)){
            if((w&MK_CONTROL)&&!isPass(typeOf(b)))change(b+bandDb,v[b+bandDb]+delta);
            else setReal(b+bandQ,val(b+bandQ)*std::pow(48.,delta));
        }
        return true;
    }
    void graphClick(Zone z,float x,float y,UINT msg,WPARAM w){
        bool dbl=msg==WM_LBUTTONDBLCLK,right=msg==WM_RBUTTONDOWN;
        if(z.id==stagePage){if(!dbl)openGraph(graph==z.choice?-1:z.choice);return;}
        if(graph<0)return;
        probe=-1;dirty=true;
        if(z.id==closeGraph){openGraph(-1);return;}
        if(z.id==resetGraph){
            for(int id=slot(graph,0);id<slot(graph,6);++id)if(v[id]!=defaults[id])change(id,defaults[id]);
            change(eqSwitch(graph),0);selection[graph]=0;return;
        }
        if(z.id==bandPick){selection[graph]=z.choice;return;}
        if(z.id==orderMenu || z.id==bandMenu){
            bool shape=z.id==bandMenu;
            int base=selectedBase();
            if(!shape && (w&MK_CONTROL)){setReal(base+bandSlope,1);return;}
            HMENU menu=CreatePopupMenu();
            for(int i=0;i<(shape?5:4);i++){
                Str label=shape?Str(shapeName(i)):std::to_wstring(6*(1+i))+L" dB/oct";
                AppendMenuW(menu,MF_STRING|(i==int(val(base+(shape?bandKind:bandSlope)))?MF_CHECKED:0),i+1,label.c_str());
            }
            POINT pt{};GetCursorPos(&pt);
            int r=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,window,nullptr);
            DestroyMenu(menu);
            if(r){if(shape)setKind(base,r-1);else setReal(base+bandSlope,r-1);}
            return;
        }
        if(dbl && justPlaced){justPlaced=false;return;}
        justPlaced=false;
        if(z.id==graphArea){
            if(right)return;
            int n=0;while(n<6 && v[slot(graph,n)]>.5)n++;
            if(n==6)return;
            selection[graph]=n;int b=selectedBase(),type=addShape(x,y);
            setReal(b+bandHz,nodeHz(x));setReal(b+bandDb,isPass(type)?0:nodeDb(y));
            setReal(b+bandKind,type);setReal(b+bandQ,initialQ(type));setReal(b+bandSlope,1);
            change(b,1);justPlaced=true;
        }else if(z.choice<6){
            selection[graph]=z.choice;int b=selectedBase();
            if(right){change(b,0);return;}
            if(dbl){typing=b+bandHz;return;}
        }else{
            int id=z.choice-6;
            if(right){
                if(id==pedalFreq)id=pedalMid;
                change(id,specs[id].norm(0));return;
            }
            if(dbl){typing=id;return;}
            pointX=id;
            if(id==pedalFreq)vertical(pedalMid);
            if(id==pedalBass||id==pedalTop)vertical(id);
        }
        if(pointX<0)pointX=selectedBase()+bandHz;
        controller->beginEdit(pointX);
        prevX=x;prevY=y;axis=0;altPending=pointX>=bandStart && (GetKeyState(VK_MENU)&0x8000);
        altCtrl=(w&MK_CONTROL)!=0;SetCapture(window);
    }
    const wchar_t* graphHint()const{
        if(probe>=0){
            bool full=true;for(int j=0;j<6;j++)if(v[slot(graph,j)]<.5)full=false;
            if(full)return L"All six bands are in use. Right-click a point to free its slot.";
            static const wchar_t* labels[]={L"Click to add a bell",L"Click to add a high-pass filter",
                L"Click to add a low shelf",L"Click to add a low-pass filter",L"Click to add a high shelf"};
            return labels[addShape(probe,probeY)];
        }
        if(hover==eqSwitch(graph))return L"Bypass the six graphic bands for this stage. The cut knobs, pedal and gain stay active.";
        if(hover==orderMenu)return L"Click or scroll for 6, 12, 18 or 24 dB/oct. Ctrl-click restores 12 dB/oct. At 6 dB/oct there is no resonance.";
        if(hover==bandMenu)return L"Choose Bell, High-pass, Low shelf, Low-pass or High shelf. Alt+Ctrl-click a point to cycle shapes.";
        if(hover==graphPoint)return L"Drag to adjust. Wheel for Q, Ctrl-wheel for gain. Alt-drag locks one axis. Right-click a numbered point to disable.";
        if(hover==resetGraph)return L"Reset the six graphic bands on this stage. Keep the cut knobs, pedal and all other stages.";
        if(graph==postStage)return L"After stage D, before power compression. Click to add • Drag for Hz and gain • Scroll for Q • Right-click to disable";
        return L"Click to add • Drag for Hz and gain • Ctrl-drag or scroll for Q • Right-click to disable • Dotted line shows cuts";
    }
    struct Plot {
        StageEQ eq;
        double cut[2]{},pedal[3]{},level[3]{},rate;
        bool steep[2]{};
        double warp(double f)const{return std::tan(pi*std::min(f/rate,.47));}
        Plot(const Values& v,int stage,double sr):rate(4*sr){
            eq.set(v,stage,rate,true);
            if(stage==postStage)return;
            for(int i=0;i<2;i++){
                int id=cutId(stage,i);
                if(v[id]>0)cut[i]=warp(plain(id,v[id]));
                steep[i]=v[inputLowSlope+2*stage+i]>.5;
            }
            if(!stage && v[pedalOn]>.5){
                pedal[0]=warp(180);pedal[1]=warp(plain(pedalFreq,v[pedalFreq]));pedal[2]=warp(2600);
                int ids[]={pedalBass,pedalMid,pedalTop};
                for(int j=0;j<3;j++)level[j]=gain(2*plain(ids[j],v[ids[j]]));
            }
        }
        double response(double hz,double& cuts)const{
            double w=warp(hz),power=1;
            for(int i=0;i<2;i++)if(cut[i]){
                double r=i?w/cut[i]:cut[i]/w;r*=r;
                power/=1+(steep[i]?r*r:r);
            }
            cuts=10*std::log10(std::max(power,1.e-12));
            if(pedal[0]){
                double r=w/pedal[0];power*=(level[0]+r*r)/(1+r*r);
                r=w/pedal[1];double t=(1-r*r)/(1.25*r);power*=(t*t+level[1])/(t*t+1);
                r=w/pedal[2];power*=(1+level[2]*r*r)/(1+r*r);
            }
            for(int j=0;j<12;j++)if(eq.mask&(1u<<j))power*=eq.c[j].magnitude(w);
            return 10*std::log10(std::max(power,1.e-12));
        }
    };
    void preview(Art a,int stage,float left,Color tint){
        auto ink=v[eqSwitch(stage)]>.5?muted:tint;
        a.box(left,321,54,24,graph==stage?shade(tint,.23f):back,graph==stage?tint:edge,6);
        a.text(L"EQ",left+2,321,22,24,10.5f,ink,true);
        Plot p(v,stage,controller->displayRate.load());
        double u;float y=333;
        for(int n=0;n<=26;n++){
            float next=333-float(std::clamp(p.response(20*std::pow(1000.,n/26.),u),-16.,16.)*.47);
            if(n)a.line(left+23+n,y,left+24+n,next,ink,1.25f);
            y=next;
        }
    }
    void drawGraph(Art a){
        const Color colors[]={mint,gold,ice,lilac,ice};
        const wchar_t* titles[]={L"Input → A",L"A → B",L"B → C",L"C → D",L"Post EQ"};
        int base=selectedBase(),type=typeOf(base);
        Color tint=colors[graph],ink=v[eqSwitch(graph)]>.5?muted:tint;
        a.box(16,80,880,222,panel,edge,15);
        a.power(38,103,ink);
        a.text(titles[graph],50,87,79,32,13,ink,true);
        zones.push_back({eqSwitch(graph),-1,{23,86,105,33}});
        for(int n=0;n<6;n++){
            float x=142+25*n;
            bool selected=n==selection[graph],enabled=v[slot(graph,n)]>.5;
            a.dot(x,103,10,selected?tint:back,enabled?tint:edge);
            a.text(std::to_wstring(n+1),x-10,93,20,20,11,selected?back:enabled?white:muted,true);
            zones.push_back({bandPick,n,{x-12,88,24,30}});
        }
        a.power(292,103,v[base]>.5?tint:muted);
        zones.push_back({base,-1,{280,88,25,30}});
        auto cell=[&](int id,float x,float w,Str label,bool enabled=true){
            a.box(x,89,w,28,enabled?back:panel,id==hover?tint:edge,6);
            if(id==typing)label=typed+L"|";
            a.text(label,x,89,w,28,12,enabled?(id==bandMenu?white:tint):muted,true);
            if(enabled)zones.push_back({id,-1,{x,89,w,28}});
        };
        cell(bandMenu,309,103,Str(shapeName(type))+L"  ▾");
        cell(base+bandHz,417,85,num(val(base+bandHz),0)+L" Hz");
        if(isPass(type))cell(orderMenu,507,92,num(6+6*val(base+bandSlope),0)+L" dB/oct ▾");
        else cell(base+bandDb,507,92,(val(base+bandDb)>0?L"+":L"")+num(val(base+bandDb))+L" dB");
        cell(base+bandQ,604,67,hasQ(base)?L"Q "+num(val(base+bandQ),2):L"Q —",hasQ(base));
        if(graph!=postStage)for(int i=0;i<5;i++)a.dot(685+4*i,103,.6f,ice,ice);
        if(graph!=postStage)a.text(L"Cuts",703,89,46,28,11,ice,true);
        key(a,resetGraph,-1,773,87,56,L"Reset");
        key(a,closeGraph,-1,834,87,50,L"Close");
        a.box(26,123,860,171,Color(15,21,29),edge,9);
        for(int n=-24;n<=24;n+=6){
            float y=nodeY(n);
            a.line(gx,y,gx+gw,y,n?Color(37,47,60):Color(75,88,104));
            a.text((n>0?L"+":L"")+std::to_wstring(n),27,y-8,34,16,10,dim);
        }
        for(int f:{20,30,40,50,60,70,80,90,100,150,200,300,400,500,600,700,800,900,1000,1500,2000,3000,4000,5000,6000,7000,8000,9000,10000,15000,20000}){
            float x=nodeX(f);bool major=f==20||f==50||f==100||f==200||f==500||f==1000||f==2000||f==5000||f==10000||f==20000;
            a.line(x,133,x,269,major?edge:Color(29,39,50));
            if(major)a.text(f<1000?std::to_wstring(f):std::to_wstring(f/1000)+L"k",x-16,272,32,18,11,dim);
        }
        Plot plot(v,graph,controller->displayRate.load());
        float last=0;
        for(int j=0;j<=402;j++){
            float x=gx+j*2;double cut;
            float y=nodeY(plot.response(nodeHz(x),cut));
            a.line(x,gy,x,y,fade(ink,32),2);
            if(j)a.line(x-2,last,x,y,ink,2);
            if(graph!=postStage && j%3==0)a.dot(x,nodeY(cut),.7f,ice,fade(ice,110));
            last=y;
        }
        if(probe>=0){
            double c,hz=nodeHz(probe);
            a.line(probe,133,probe,269,muted);
            a.box(std::clamp(probe+9,64.f,732.f),138,131,21,field,edge,4);
            a.text(num(hz,0)+L" Hz    "+num(plot.response(hz,c))+L" dB",std::clamp(probe+9,64.f,732.f),138,131,21,11,white);
        }
        auto point=[&](float x,float y,int n,Str label,Color color,bool selected){
            if(selected)a.dot(x,y,13,fade(color,26),fade(color,95));
            a.dot(x,y,9,selected?color:panel,color,1.5f);
            a.text(label,x-10,y-10,20,20,11,selected?back:color,true);
            zones.insert(zones.begin(),{graphPoint,n,{x-10,y-10,20,20}});
        };
        for(int j=0;graph!=postStage && j<2;j++){
            int id=cutId(graph,j);
            if(v[id]>0){
                float x=nodeX(std::max(20.,val(id)));
                a.line(x,252,x,269,ice,1.5f);
                point(x,259,6+id,j?L"H":L"L",ice,false);
            }
        }
        if(!graph && v[pedalOn]>.5){
            for(int id:{pedalBass,pedalFreq,pedalTop}){
                double f=id==pedalBass?180:id==pedalTop?2600:val(id);
                point(nodeX(f),nodeY(val(id==pedalFreq?pedalMid:id)),6+id,L"P",gold,false);
            }
        }
        for(int k=1;k<=6;k++){
            int n=(selection[graph]+k)%6,b=slot(graph,n);
            if(v[b]>.5)point(nodeX(val(b+bandHz)),nodeY(pointDb(b)),n,std::to_wstring(n+1),ink,n==selection[graph]);
        }
        zones.push_back({graphArea,-1,{gx,133,gw+1,gh+1}});
    }
