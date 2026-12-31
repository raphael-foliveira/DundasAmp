#include "Plugin.h"
#include "Dsp.h"

#include "public.sdk/source/common/pluginview.h"
#include "pluginterfaces/base/keycodes.h"
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commdlg.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstring>
#include <cwchar>
#include <memory>
#include <optional>
#include <chrono>

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace Gdiplus;

namespace dundasamp {
namespace {
constexpr int width=1040,height=526;
constexpr wchar_t windowClass[]=L"DundasAmpEditor_E13C779B";
const ViewRect initialRect(0,0,width,height);
const Color back(15,19,26), panel(25,31,41), field(34,42,54), edge(49,60,75),
            white(238,244,249), dim(164,178,196), muted(110,128,149),
            mint(96,232,196), lilac(186,157,255), gold(255,185,98),
            ice(119,191,252), salmon(255,130,126);
using Str=std::wstring;
Color fade(Color c,int alpha) { return Color(BYTE(alpha),c.GetR(),c.GetG(),c.GetB()); }
Color shade(Color c,float factor) {
    auto channel=[factor](BYTE v){return BYTE(std::min(255.f,v*factor));};
    return Color(channel(c.GetR()),channel(c.GetG()),channel(c.GetB()));
}
Str wide(const std::string& s) { return {s.begin(),s.end()}; }
Str num(double x,int digits=1)
{
    wchar_t buf[40];
    swprintf_s(buf,L"%.*f",digits,x);
    return buf;
}
void roundedPath(GraphicsPath& path, float x, float y, float w, float h, float r)
{
    path.AddArc(x, y, r, r, 180.f, 90.f);
    path.AddArc(x + w - r, y, r, r, 270.f, 90.f);
    path.AddArc(x + w - r, y + h - r, r, r, 0.f, 90.f);
    path.AddArc(x, y + h - r, r, r, 90.f, 90.f);
    path.CloseFigure();
}

void rounded(Graphics& canvas, float x, float y, float w, float h, float r, Color fill, Color edge)
{
    GraphicsPath path;
    roundedPath(path, x, y, w, h, r);
    SolidBrush brush(fill);
    Pen pen(edge);
    canvas.FillPath(&brush, &path);
    canvas.DrawPath(&pen, &path);
}


struct Art {
    Graphics& g;
    void box(float x,float y,float w,float h,Color fill,Color rim,float radius=12) {
        rounded(g,x,y,w,h,radius,fill,rim);
    }
    void text(const Str& t,float x,float y,float w,float h,float size,Color c,bool bold=false,bool center=true) {
        Font font(L"Segoe UI",size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
        SolidBrush brush(c);
        StringFormat fmt;
        fmt.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);
        fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
        g.DrawString(t.c_str(),-1,&font,RectF(x,y,w,h),&fmt,&brush);
    }
    void line(float x,float y,float u,float v,Color c,float w=1) {
        Pen p(c,w);
        p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawLine(&p,x,y,u,v);
    }
    void dot(float x,float y,float r,Color fill,Color rim,float w=1) {
        SolidBrush b(fill);
        Pen p(rim,w);
        g.FillEllipse(&b,x-r,y-r,2*r,2*r);
        g.DrawEllipse(&p,x-r,y-r,2*r,2*r);
    }
    void power(float x,float y,Color c) {
        Pen p(c,1.8f);
        p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawArc(&p,x-6.f,y-5.5f,12.f,12.f,-53.f,286.f);
        line(x,y-7,x,y-.5f,c,1.8f);
    }
};

struct StageDisplay {
    PeakDisplay left,right;
    bool over()const{return left.held>0 || right.held>0;}
    bool update(Levels l,double t){
        bool a=left.update(l.left,t),b=right.update(l.right,t);
        return a||b;
    }
};
enum Action { loadIR=parameterCount,clearIR,presets };
struct Zone {int id,choice;RectF bounds;};
class Editor final : public CPluginView {
public:
    explicit Editor(Controller* owner) : CPluginView(&initialRect), controller(owner)
    {
        v=defaults;
    }
    ~Editor() override { close(); }

    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) override
    {
        return type && std::strcmp(type, kPlatformTypeHWND) == 0 ? kResultTrue : kResultFalse;
    }

    tresult PLUGIN_API attached(void* parent, FIDString type) override
    {
        if (!parent || window || isPlatformTypeSupported(type) != kResultTrue)
            return kResultFalse;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           windowClass, &instance);
        if (!instance)
            return kResultFalse;
        WNDCLASSW wc {};
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = dispatch;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = windowClass;
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return kResultFalse;
        GdiplusStartupInput startup;
        if (GdiplusStartup(&graphicsToken, &startup, nullptr) != Ok)
            return kResultFalse;
        window = CreateWindowExW(0, windowClass, L"DundasAmp", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                 0, 0, rect.getWidth(), rect.getHeight(), static_cast<HWND>(parent),
                                 nullptr, instance, this);
        if (!window) {
            close();
            return kResultFalse;
        }
        controller->pollMeters();
        DragAcceptFiles(window,TRUE);
        sync();
        SetTimer(window,1,24,nullptr);
        return CPluginView::attached(parent, type);
    }

    tresult PLUGIN_API removed() override
    {
        close();
        return CPluginView::removed();
    }

    tresult PLUGIN_API onSize(ViewRect* size) override
    {
        if (!size || size->getWidth() <= 0 || size->getHeight() <= 0)
            return kInvalidArgument;
        dirty=true;
        if (window)
            SetWindowPos(window, nullptr, 0, 0, size->getWidth(), size->getHeight(),
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        return CPluginView::onSize(size);
    }

    tresult PLUGIN_API canResize() override { return kResultTrue; }

    tresult PLUGIN_API checkSizeConstraint(ViewRect* r) override {
        if(!r)return kInvalidArgument;
        r->right=r->left+std::clamp(r->getWidth(),840,1984);
        r->bottom=r->top+int(std::round(double(r->getWidth())*height/width));
        return kResultTrue;
    }
private:
    static LRESULT CALLBACK dispatch(HWND hwnd, UINT message, WPARAM w, LPARAM l)
    {
        if (message == WM_NCCREATE) {
            auto* editor = static_cast<Editor*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(editor));
            editor->window = hwnd;
        }
        auto* editor = reinterpret_cast<Editor*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        return editor ? editor->handle(hwnd, message, w, l) : DefWindowProcW(hwnd, message, w, l);
    }
    void close()
    {
        endDrag();
        if (window) { KillTimer(window,1); DestroyWindow(window); }
        if (instance) { UnregisterClassW(windowClass,instance); instance=nullptr; }
        layer.reset();
        layerPixels.clear();
        framePixels.clear();
        if (graphicsToken) { GdiplusShutdown(graphicsToken); graphicsToken=0; }
    }
    static double seconds() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    float sx() const { return float(rect.getWidth())/width; }

    float sy() const {return float(rect.getHeight())/height;}
    void sync(){
        if(rev!=controller->revision()){rev=controller->revision();ir=controller->source();dirty=true;}
        for(int i=0;i<parameterCount;i++){
            double n=controller->getParamNormalized(i);
            if(v[i]!=n){v[i]=n;dirty=true;}
        }
    }
    void apply(int id,double n){
        if(!std::isfinite(n))return;
        v[id]=snap(id,std::clamp(n,0.,1.));
        controller->setParamNormalized(id,v[id]);
        controller->performEdit(id,v[id]);
        dirty=true; InvalidateRect(window,nullptr,FALSE);
    }
    void change(int id,double n){
        controller->beginEdit(id);apply(id,n);controller->endEdit(id);
    }
    void endDrag(){
        if(drag>=0){int id=drag;drag=-1;controller->endEdit(id);}
        if(window && GetCapture()==window)ReleaseCapture();
    }
    void finishType(bool accept){
        int id=typing;typing=-1;
        if(accept && id>=0 && !typed.empty()){
            wchar_t* end=nullptr;
            double val=std::wcstod(typed.c_str(),&end);
            if(end && !*end && std::isfinite(val))change(id,specs[id].norm(val));
        }
        typed.clear();dirty=true;
        if(window)InvalidateRect(window,nullptr,FALSE);
    }
    Zone hit(float x,float y)const{
        for(const auto& z:zones)if(z.bounds.Contains(x,y))return z;
        return {-1,-1,{}};
    }
    void tick(){
        sync();
        double t=seconds();
        auto m=controller->pollMeters();
        bool update=inMeter.update(m.input,t);
        update=outMeter.update(m.output,t)||update;
        if(dirty||update)InvalidateRect(window,nullptr,FALSE);
    }
    LRESULT handle(HWND h,UINT msg,WPARAM w,LPARAM l){
        float x=GET_X_LPARAM(l)/sx(), y=GET_Y_LPARAM(l)/sy();
        switch(msg){
        case WM_TIMER: tick();return 0;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);draw(dc);EndPaint(h,&ps);return 0;}
        case WM_PRINTCLIENT:draw(reinterpret_cast<HDC>(w));return 0;
        case WM_LBUTTONDBLCLK: case WM_LBUTTONDOWN: {
            SetFocus(h);finishType(true);endDrag();
            auto z=hit(x,y);int i=z.id;
            if(i<0)return 0;
            if(i==loadIR){if(msg==WM_LBUTTONDOWN)browse();return 0;}
            if(i==clearIR){if(msg==WM_LBUTTONDOWN && ir.frames())load(L"");return 0;}
            if(i==presets){if(msg==WM_LBUTTONDOWN)recall();return 0;}
            if(w&MK_CONTROL){change(i,defaults[i]);return 0;}
            if(z.choice>=0){change(i,specs[i].norm(z.choice));return 0;}
            if(specs[i].steps()==1){change(i,v[i]<.5);return 0;}
            if(msg==WM_LBUTTONDBLCLK){
                if(!specs[i].steps()){typing=i;dirty=true;InvalidateRect(h,nullptr,FALSE);}
                else change(i,defaults[i]);
                return 0;
            }
            drag=i;lastY=y;value=v[i];controller->beginEdit(i); SetCapture(h);return 0;
        }
        case WM_MOUSEMOVE:
            if(drag>=0){
                value=std::clamp(value+(lastY-y)/((w&MK_SHIFT)?1500.:165.),0.,1.);
                lastY=y;apply(drag,value);
            }else{
                int id=hit(x,y).id;
                if(hover!=id){hover=id;dirty=true;TRACKMOUSEEVENT ev{sizeof(ev),TME_LEAVE,h,0};TrackMouseEvent(&ev);}
            }
            return 0;
        case WM_MOUSELEAVE:hover=-1;dirty=true;return 0;
        case WM_LBUTTONUP: case WM_CAPTURECHANGED: endDrag();return 0;
        case WM_MOUSEWHEEL:{
            POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&p);
            int id=hit(p.x/sx(),p.y/sy()).id;
            if(id>=0 && id<parameterCount && drag<0){
                int steps=specs[id].steps();
                double inc=steps?1./steps:((w&MK_SHIFT)?.001:.01);
                change(id,v[id]+(GET_WHEEL_DELTA_WPARAM(w)>0?inc:-inc));
            }
            return 0;
        }
        case WM_DROPFILES:{
            auto drop=reinterpret_cast<HDROP>(w);
            wchar_t path[32768]{};
            if(DragQueryFileW(drop,0,path,32768))load(path);
            DragFinish(drop);return 0;
        }
        case WM_KILLFOCUS:finishType(true);endDrag();return 0;
        case WM_GETDLGCODE:if(typing>=0)return DLGC_WANTALLKEYS;break;
        case WM_KEYDOWN:
            if(typing>=0 && (w==VK_RETURN||w==VK_ESCAPE)){finishType(w==VK_RETURN);return 0;}
            break;
        case WM_CHAR:
            if(typing>=0){
                if(w==13 || w==27)finishType(w==13);
                else if(w==8){if(!typed.empty())typed.pop_back();}
                else if(typed.size()<10 && ((w>='0'&&w<='9')||w=='-'||w=='.'||w=='+'))typed+=wchar_t(w);
                dirty=true;return 0;
            }break;
        case WM_NCDESTROY:SetWindowLongPtrW(h,GWLP_USERDATA,0);window=nullptr;break;
        }
        return DefWindowProcW(h,msg,w,l);
    }
    static constexpr float panelHeight=height-112,railMid=966,barTop=125,barEnd=height-69;
    float pitch() const { return (barEnd-barTop)/66; }
    static float railX(int stage) { return railMid+(stage?36:-36); }
    void railFace(Art a) {
        const float floor=barEnd,step=pitch();
        a.box(906,80,120,panelHeight,Color(18,24,32),Color(55,65,76),16);
        a.box(909,83,114,panelHeight-6,Color(12,15,19),Color(5,7,10),12);
        for(int stage:{0,1}) {
            const float x=railX(stage);
            a.text(stage?L"OUT":L"IN",x-17,88,34,20,12,white,true);
            for(int ch:{0,1}) {
                const float u=x+(ch?2:-14);
                a.text(ch?L"R":L"L",u-2,floor+3,16,16,10,dim,true);
                for(int i=0;i<66;++i) {
                    SolidBrush off(i<48?Color(43,26,27):i<60?Color(52,32,28):Color(54,22,28));
                    a.g.FillRectangle(&off,u,barTop+(65-i)*step+1,12.f,step-2);
                }
            }
        }
        a.text(L"dBFS",railMid-20,floor+13,40,20,10,dim,true);
        for(int db=-60;db<=6;db+=3) {
            const float y=barTop+(6-db)*step;
            const bool major=db%6==0;
            const Color ink=db>=0?Color(255,144,121):db>=-12?Color(239,199,131):Color(174,184,193);
            for(int sign:{-1,1})
                a.line(railMid+20*sign,y,railMid+(major?15:18)*sign,y,major?ink:muted);
            if(major) {
                Str sign=db<0?L"−":db>0?L"+":L"";
                a.text(sign+std::to_wstring(std::abs(db)),railMid-15,y-9,30,18,11,ink,true);
            }
        }
    }
    void stageMeters(Art a,int stage,const StageDisplay& m) {
        const float x=railX(stage),step=pitch();
        auto lamp=[&](float u,float v) {
            if(m.over()) a.dot(u,v,5,Color(60,255,67,51),Color(35,255,67,51));
            a.dot(u,v,2.8f,m.over()?Color(255,70,54):Color(48,35,38),
                  m.over()?Color(255,184,149):Color(70,45,43));
        };
        lamp(x+(stage?-19:19),98);
        SolidBrush ember(Color(225,89,63)),warm(Color(244,133,90)),hot(Color(255,69,67));
        SolidBrush shine(Color(75,255,242,199));
        auto segments=[](double db) { return int(std::ceil(std::clamp(db+60.,0.,66.))); };
        for(int ch:{0,1}) {
            const auto& p=ch?m.right:m.left;
            const float u=x+(ch?2:-14);
            const int count=segments(p.level);
            for(int i=0;i<count;++i) {
                const float top=barTop+(65-i)*step+1;
                a.g.FillRectangle(i<48?&ember:i<60?&warm:&hot,u,top,12.f,step-2);
                a.g.FillRectangle(&shine,u,top,12.f,.9f);
            }
            if(p.held>-60 && p.held>=p.level) {
                SolidBrush mark(p.held>0?Color(255,122,96):Color(255,221,176));
                a.g.FillRectangle(&mark,u,barTop+(66-segments(p.held))*step+1,12.f,2.6f);
            }
        }
    }
    void keyFace(Art a,float x,float y,float w,float h,bool active) {
        a.box(x,y,w,h,Color(7,9,12),Color(5,7,10),8);
        GraphicsPath face;
        roundedPath(face,x+1,y+1,w-2,h-2,6);
        LinearGradientBrush fill(PointF(x,y),PointF(x,y+h),
            active?Color(85,65,45):Color(54,60,70),
            active?Color(49,39,32):Color(32,38,46));
        a.g.FillPath(&fill,&face);
        Pen edge(active?Color(154,108,60):Color(65,73,85));
        a.g.DrawPath(&edge,&face);
        a.line(x+4,y+2,x+w-4,y+2,active?Color(144,102,61):Color(88,94,101));
        a.line(x+4,y+h-2,x+w-4,y+h-2,active?Color(154,108,60):Color(21,23,27));
        if(active) a.line(x+w*.36f,y+h-3,x+w*.64f,y+h-3,Color(231,163,88),1.6f);
    }
    Color keyText(bool active) const {
        return active?Color(255,214,156):Color(205,210,219);
    }
    void dial(Art a,float x,float y,float r,int id,Color tint) {
        const float angle=float(v[id])*270;
        const float start=
            (specs[id].low<0 && specs[id].high>0 ? float(specs[id].norm(0))*270:0);
        auto spoke=[&](float deg,float from,float to,Color color,float w) {
            float dx=float(std::cos((135+deg)*pi/180)),dy=float(std::sin((135+deg)*pi/180));
            a.line(x+from*dx,y+from*dy,x+to*dx,y+to*dy,color,w);
        };
        auto disc=[&](float radius,Color hi,Color lo) {
            LinearGradientBrush b(PointF(x-radius*.4f,y-radius),PointF(x+radius*.4f,y+radius),hi,lo);
            a.g.FillEllipse(&b,x-radius,y-radius,radius*2,radius*2);
        };
        const Color ink(11,12,14), ivory(255,240,203), porcelain(255,250,232);
        auto arc=[&](float f,float from,float to,Color c,float w) {
            Pen p(c,w);
            const float R=f*r;
            p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
            if (std::abs(to-from)>.1f)
                a.g.DrawArc(&p,RectF(x-R,y-R,R*2,R*2),135.f+from,to-from);
        };
        auto slot=[&](float from,float to,float w,Color c) {
            const float rad=(135+angle)*float(pi/180.);
            const float X=cosf(rad)*r,Y=sinf(rad)*r;
            Pen p(c,w);
            a.g.DrawLine(&p,x+from*X,y+from*Y,x+to*X,y+to*Y);
        };
        a.dot(x,y+r*.10f,r*.90f,Color(142,0,0,0),Color(61,0,0,0),r*.11f);
        disc(r*.923f,ink,Color(62,64,65));
        disc(r*.895f,Color(9,9,11),Color(3,4,6));
        disc(r*.838f,Color(93,95,98),Color(22,23,25));
        disc(r*.808f,Color(49,51,55),Color(10,11,13));
        disc(.764f*r,Color(113,115,117),Color(6,7,8));
        disc(.727f*r,Color(55,57,59),Color(24,25,27));
        arc(.655f,0.f,359.94f,fade(ink,110),.85f);
        arc(.622f,130.f,308.f,fade(porcelain,16),.86f);
        slot(.164f,.855f,.165f*r,ink);
        slot(.19f,.84f,.11f*r,ivory);
        // All sixteen amp knobs are continuous. Discrete controls use buttons.
        const int ticks=specs[id].steps();
        if(ticks>1){
            for(int i=0;i<=ticks;i++)spoke(270.f*i/ticks,r+1,r+4,ivory,1.2f);
        }else spoke(135,r+1,r+3,ivory,1.1f);
        arc(.98f,0,270,Color(69,74,79),1.6f);
        arc(.98f,start,angle,tint,r*.035f+1.32f);
    }

    void load(const Str& path){
        error=!controller->load(path);
        if(!error && !path.empty() && v[irOn]<.5)change(irOn,1);
        sync();dirty=true;InvalidateRect(window,nullptr,FALSE);
    }
    void browse(){
        wchar_t path[32768]{};
        OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=window;
        f.lpstrFilter=L"Wave impulse (*.wav)\0*.wav\0\0";
        f.lpstrFile=path;f.nMaxFile=32768;f.lpstrTitle=L"DundasAmp — Load impulse response";
        f.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
        if(GetOpenFileNameW(&f))load(path);
    }
    static constexpr double clean[]={0,0,3,5,5,5,-3,1,45,12000,30,10500,20,13000,0,5,0,0,0};
    Str presetTitle()const{
        bool tight=true,open=true;
        for(int i=0;i<parameterCount;i++)if(i!=irOn && i!=bypass){
            tight &= std::abs(v[i]-defaults[i])<1.e-6;
            open &= std::abs(v[i]-specs[i].norm(clean[i]))<1.e-6;
        }
        return tight?L"Tight rhythm":open?L"Open clean":L"Custom";
    }
    void recall(){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,1,L"Tight rhythm");
        AppendMenuW(menu,MF_STRING,2,L"Open clean");
        POINT p{};GetCursorPos(&p);
        int r=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,window,nullptr);
        DestroyMenu(menu);
        if(!r)return;
        for(int i=0;i<parameterCount;i++)if(i!=irOn && i!=bypass)change(i,r==1?defaults[i]:specs[i].norm(clean[i]));
    }
    Str readout(int id)const{
        if(typing==id)return typed+L"|";
        const double x=plain(id,v[id]);
        if(id>=abLow && id<=cdHigh)return x==0?L"Off":x>=1000?num(x/1000,2)+L" kHz":num(x,0)+L" Hz";
        if(id==inputTrim||id==outputTrim||id>=abGain)return (x>.049?L"+":L"")+num(x)+L" dB";
        return num(x);
    }
    void key(Art a,int id,int choice,float x,float y,float w,const Str& title,bool active=false){
        keyFace(a,x,y,w,32,active);
        a.text(title,x,y,w,32,13,hover==id?white:keyText(active),true);
        zones.push_back({id,choice,{x,y,w,32}});
    }
    void header(Art a){
        for (int i=0;i<3;++i) {
            float y=28.f+i*8;
            Pen p(i==1?mint:fade(mint,175),3.3f);
            p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
            a.g.DrawBezier(&p,21.f,y+3,33.f,y-16,41.f,y+14,55.f,y-5);
        }
        a.text(L"DundasAmp",65,7,151,33,23,white,true,false);
        a.text(L"D U N D A S   D S P",68,37,132,20,10,dim,true,false);
        railFace(a);
        a.line(224,17,224,55,edge);
        a.text(L"VOICE",246,20,65,32,12,dim,true);
        for(int i=0;i<3;i++)key(a,voice,i,320+i*87,20,83,wide(specs[voice].options[i]),plain(voice,v[voice])==i);
        a.line(607,17,607,55,edge);
        a.text(L"PRESET",626,20,72,32,12,dim,true);
        keyFace(a,708,20,187,32,false);
        a.text(presetTitle(),722,20,147,32,13,hover==presets?white:dim,true,false);
        a.text(L"▾",860,20,32,32,15,white,true);
        zones.push_back({presets,-1,{708,20,187,32}});
        a.dot(966,36,21,panel,edge);
        auto save=a.g.Save();a.g.TranslateTransform(966,36);a.g.ScaleTransform(1.45f,1.45f);
        a.power(0,0,v[bypass]>.5?salmon:mint);a.g.Restore(save);
        zones.push_back({bypass,-1,{939,9,54,54}});
    }
    void ampFace(Art a){
        // Rounded case, textured binding, inset metal front, brass rails.
        a.box(16,80,880,222,Color(8,11,15),edge,20);
        a.box(19,83,874,216,Color(32,35,39),Color(65,69,77),17);
        unsigned seed=123;
        for(int y=85;y<296;y+=2)for(int x=26;x<886;x+=4){
            if(x>36 && x<876 && y>97 && y<282)continue;
            seed=1664525u*seed+1013904223u;
            float u=x+((seed>>30)&1);
            a.line(u,float(y),u+1,float(y)+.4f,Color(BYTE(10+(seed>>27)),148,150,153),1);
        }
        a.box(29,95,854,191,Color(12,13,15),Color(9,10,11),10);
        LinearGradientBrush metal(PointF(0,98),PointF(0,283),Color(47,53,61),Color(20,24,30));
        a.g.FillRectangle(&metal,32,98,848,185);
        for(int y=99;y<283;y+=2)a.line(33,float(y),879,float(y),Color(14,8,9,10));
        for(float y:{95.f,284.f}){
            a.line(34,y,878,y,Color(121,91,52),3.5f);
            a.line(35,y-1,877,y-1,Color(230,201,148),1.2f);
        }
        for(float x:{47.f,865.f})for(float y:{112.f,267.f}){
            a.dot(x,y+1,5,Color(9,12,16),Color(74,74,73));
            a.dot(x,y,4,Color(144,140,128),Color(26,24,23));
            a.line(x-2,y+2,x+2,y-2,Color(38,34,28),1.4f);
        }
        const wchar_t* labels[]={L"INPUT",L"DRIVE",L"BASS",L"MID",L"TREBLE",L"PRESENCE",L"OUTPUT"};
        constexpr int order[]={inputTrim,drive,bass,middle,treble,presence,outputTrim};
        for(int i=0;i<7;i++){
            const int id=order[i];
            float x=102+118*i;
            Color tint=id==drive?gold:id==presence?lilac:id==inputTrim||id==outputTrim?mint:ice;
            a.text(labels[i],x-60,107,120,22,14,hover==id?tint:white,true);
            // Numbers belong to the metal faceplate, outside the standard dial.
            if(id!=inputTrim && id!=outputTrim)for(int n=0;n<=10;n+=2){
                const float theta=float((135+27*n)*pi/180);
                a.text(std::to_wstring(n),x+50*cosf(theta)-10,195+50*sinf(theta)-8,20,16,10.5f,dim,true);
            }
            dial(a,x,195,39,id,tint);
            a.text(readout(id),x-57,245,114,25,15,typing==id?white:tint,true);
            zones.push_back({id,-1,{x-58,103,116,170}});
        }
        for(float x:{279.f,751.f})a.line(x,122,x,258,Color(68,149,157,168),1);
    }
    void filterPair(Art a,int i,Color tint){
        float x=16+i*220;
        a.box(x,314,210,180,panel,edge,16);
        a.line(x+12,314,x+198,314,tint,2);
        const wchar_t* stages[]={L"Stage A  →  B",L"Stage B  →  C",L"Stage C  →  D"};
        a.text(stages[i],x+8,321,194,24,15,tint,true);
        a.line(x+13,351,x+197,351,edge);
        const wchar_t* labels[]={L"Low cut",L"High cut",L"Gain"};
        for(int j=0;j<3;j++){
            int id=j==2?abGain+i:abLow+i*2+j;
            float cx=x+37+68*j;
            a.text(labels[j],cx-34,359,68,21,12.5f,hover==id?white:dim,true);
            dial(a,cx,419,27,id,tint);
            a.text(readout(id),cx-34,457,68,22,12,typing==id?white:tint,true);
            zones.push_back({id,-1,{cx-34,356,68,126}});
        }
    }
    void loader(Art a){
        const bool ready=ir.frames()!=0,on=ready && v[irOn]>.5;
        const Color light=on?mint:muted;
        a.box(676,314,220,180,panel,edge,16);
        a.line(688,314,884,314,mint,2);
        a.power(696,334,light);
        a.text(L"Impulse response",711,321,128,25,13,white,true,false);
        a.text(!ready?L"EMPTY":on?L"ON":L"OFF",836,321,55,25,10,light,true);
        zones.push_back({ready?int(irOn):int(loadIR),-1,{683,316,206,33}});
        a.box(688,352,196,87,Color(11,16,22),edge,10);
        if(ready){
            auto label=ir.name;
            if(label.size()>22)label=label.substr(0,11)+L"…"+label.substr(label.size()-10);
            a.text(label,690,354,192,21,12.5f,white,true);
            float top=.000001f;
            for(float z:ir.samples)top=std::max(top,std::abs(z));
            a.line(698,396,874,396,edge);
            for(int j=0;j<88;j++){
                float peak=0;
                int n=int(ir.samples.size());
                for(int i=j*n/88;i<(j+1)*n/88;i++)peak=std::max(peak,std::abs(ir.samples[i]));
                float h=17*std::sqrt(peak/top);
                a.line(699+j*2,396-h,699+j*2,396+h,light,1.4f);
            }
            Str detail=(ir.channels==1?Str(L"Mono"):Str(L"Stereo"))+L"   ·   "+num(ir.rate/1000.,1)+L" kHz   ·   "+
                       num(1000.*ir.frames()/ir.rate,1)+L" ms"+(ir.truncated?L" (cut)":L"");
            a.text(detail,688,413,196,22,11.f,dim);
        }else{
            // Waveform glyph, also a click target.
            for(int j=-4;j<=4;j++){
                float h=j==0?11:std::abs(j)==2?7:std::abs(j)==1?5:3;
                a.line(786+4*j,375-h,786+4*j,375+h,mint,2);
            }
            a.text(L"Drop a WAV here",688,388,196,23,14,white,true);
            a.text(L"Raw amp until loaded",688,410,196,21,12,dim);
        }
        zones.push_back({loadIR,-1,{688,352,196,87}});
        key(a,loadIR,-1,688,449,113,ready?L"Replace IR…":L"Load IR…");
        if(ready)key(a,clearIR,-1,807,449,77,L"Clear");
        else {
            a.box(807,449,77,32,field,edge,8);
            a.text(L"Clear",807,449,77,32,13,muted,true);
        }
    }
    void paintControls(Art a){
        zones.clear();header(a);ampFace(a);
        filterPair(a,0,gold);filterPair(a,1,ice);filterPair(a,2,lilac);
        loader(a);
        static constexpr const wchar_t* tips[]={
            L"Voice changes the gain curve only. Unity passes the original input, including its level.",
            L"Adjust the level into stage A. Aim for DI peaks near −12 dBFS.",
            L"Increase gain across all four stages. Try 3 for Clean and 7 for Tight.",
            L"Low shelf at 175 Hz. Set to 5 for flat.",
            L"Midrange at 790 Hz. Set to 5 for flat.",
            L"High shelf at 2.6 kHz. Set to 5 for flat.",
            L"Output level after the impulse response. Watch the OUT meter for peaks.",
            L"Switch the loaded impulse in or out. The file stays saved in the project.",
            L"Reduce bass before stage B for tighter palm mutes. Enter Hz or turn to 0 for Off.",
            L"Filter high frequencies before stage B. Enter Hz or turn to 0 for Off.",
            L"Reduce bass before the main clipping stage. Enter Hz or turn to 0 for Off.",
            L"Smooth the main clipping stage. Try 4000–6000 Hz. Set to 0 for Off.",
            L"Control how much low end reaches stage D. Enter Hz or turn to 0 for Off.",
            L"Roll off top end before the final stage. Enter Hz or turn to 0 for Off.",
            L"Bypass the entire plug-in with latency compensation.",
            L"Presence adds or softens pick attack around 3.6 kHz. Set to 5 for flat, 0 for −6 dB or 10 for +6 dB.",
            L"Gain after the A → B filters. Adjust how hard stage B clips. Ctrl-click for 0 dB.",
            L"Gain after the B → C filters. Adjust the main clipping stage. Ctrl-click for 0 dB.",
            L"Gain after the C → D filters. Drive the last stage before the tone controls. Ctrl-click for 0 dB.",
            L"Load a mono or stereo WAV. Up to 250 ms or 32,768 samples per channel.",
            L"Unload the impulse and return to the raw amp.",
            L"Recall voice, gain, tone and filters together. Keeps your impulse settings."
        };
        static_assert(sizeof(tips)/sizeof(*tips)==presets+1);
        int tip=typing>=0?typing:drag>=0?drag:hover;
        auto text=error?L"Could not read that WAV. Choose a non-silent mono or stereo PCM or float impulse.":
            v[bypass]>.5?L"Bypassed. Click the power button to return to the amp.":
            tip>=0?tips[tip]:v[voice]==1?L"Unity passes the original signal. Select Clean or Tight to hear the amp.":
            L"Drag to adjust. Shift for fine tuning, Ctrl-click to reset, double-click to enter a value.";
        a.text(text,18,height-29,865,26,12,error?salmon:dim,false,false);
        a.text(L"DundasAmp   0.2.0",899,height-29,130,26,11.5f,muted,true);
    }
    void draw(HDC dc)
    {
        RECT rc{};
        GetClientRect(window,&rc);
        int w=rc.right,h=rc.bottom;
        if (w<=0 || h<=0) return;
        if (!layer || layer->GetWidth()!=unsigned(w) || layer->GetHeight()!=unsigned(h)) {
            layer.reset();
            layerPixels.resize(size_t(w)*h);
            framePixels.resize(size_t(w)*h);
            layer=std::make_unique<Bitmap>(w,h,4*w,PixelFormat32bppPARGB,
                                           reinterpret_cast<BYTE*>(layerPixels.data()));
            dirty=true;
        }
        auto configure=[&](Graphics& g) {
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            g.ScaleTransform(sx(),sy());
        };
        if (dirty) {
            Graphics g(layer.get());
            g.Clear(back);
            configure(g);
            paintControls({g});

            dirty=false;
        }
        std::memcpy(framePixels.data(),layerPixels.data(),size_t(w)*h*4);
        {
            Bitmap frame(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(framePixels.data()));
            Graphics g(&frame);configure(g);
            Art a{g};
            stageMeters(a,0,inMeter);stageMeters(a,1,outMeter);
        }
        BITMAPINFO info{};
        auto& header=info.bmiHeader;
        header.biSize=sizeof(header);
        header.biWidth=w;
        header.biHeight=-h;
        header.biPlanes=1;
        header.biBitCount=32;
        SetDIBitsToDevice(dc,0,0,w,h,0,0,0,h,framePixels.data(),&info,DIB_RGB_COLORS);
    }

    std::vector<unsigned> layerPixels,framePixels;
    std::unique_ptr<Bitmap> layer;
    IPtr<Controller> controller;
    HMODULE instance=nullptr;
    HWND window=nullptr;
    ULONG_PTR graphicsToken=0;

    bool dirty=true,error=false;
    IR ir;
    unsigned rev=~0u;
    Values v=defaults;
    std::vector<Zone> zones;
    StageDisplay inMeter,outMeter;
    int drag=-1,typing=-1,hover=-1;
    Str typed;
    double lastY=0,value=0;
};
}
IPlugView* PLUGIN_API Controller::createView(FIDString type)
{
    return type && std::strcmp(type, ViewType::kEditor) == 0 ? new Editor(this) : nullptr;
}

} // namespace dundasamp
