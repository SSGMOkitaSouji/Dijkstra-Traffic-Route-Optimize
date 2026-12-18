#include "graphics_ui.h"

#include <windows.h>
#include <commdlg.h>
#include <wininet.h>
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#include <direct.h>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "dijkstra.h"
#include "map_data.h"

namespace gp = Gdiplus;

namespace {

const double PI = 3.14159265358979323846;
const UINT WM_NETDATA = WM_APP + 1;

std::wstring toWide(const std::string& s) {
    if(s.empty())return {};
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);
    if(n<=0)return std::wstring(s.begin(),s.end());
    std::wstring w((size_t)n,L'\0');
    MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),&w[0],n);
    return w;
}

gp::Color rgb(unsigned hex,int alpha=255) {
    return gp::Color((BYTE)alpha,(BYTE)(hex>>16),(BYTE)(hex>>8),(BYTE)hex);
}

struct Theme {
    unsigned bg,header,panel,card,border,text,muted,mapBg,grid;
};
const Theme DARK ={0x071226,0x08142B,0x0E1C36,0x0B1830,0x223657,0xEEF3FF,0x95A6C6,0x131F35,0x22314E};
const Theme LIGHT={0xE9EEF7,0xFFFFFF,0xFFFFFF,0xF3F6FC,0xCDD7E8,0x13213C,0x5A6A88,0xE4EAF3,0xCBD5E6};

const unsigned CYAN=0x2FD0D6,GREEN=0x35C976,BLUE=0x3B7BEA,RED=0xEF5361,
               ORANGE=0xF5A93B,PURPLE=0x7C83FF;

// ---------------------------------------------------------------------------
// Background downloader: map tiles and OSRM road geometry never block the UI.
// ---------------------------------------------------------------------------
class Downloader {
public:
    struct Job { std::string key,url,cache; bool road; };

    void start(HWND window) {
        hwnd=window;
        InitializeCriticalSection(&lock);
        wake=CreateEventA(nullptr,FALSE,FALSE,nullptr);
        thread=CreateThread(nullptr,0,&Downloader::entry,this,0,nullptr);
    }
    void stop() {
        if(!thread)return;
        quit=true;
        SetEvent(wake);
        WaitForSingleObject(thread,9000);
        CloseHandle(thread); thread=nullptr;
    }
    void request(const Job& job) {
        EnterCriticalSection(&lock);
        if(pending.insert(job.key).second) {
            if(job.road)jobs.push_back(job);
            else jobs.push_front(job);          // tiles first
        }
        LeaveCriticalSection(&lock);
        SetEvent(wake);
    }
    // Forget failures so that reloading a map tries them again.
    void retry() {
        EnterCriticalSection(&lock);
        jobs.clear(); pending.clear();
        LeaveCriticalSection(&lock);
    }
    bool take(Job& job,std::vector<unsigned char>& bytes) {
        EnterCriticalSection(&lock);
        bool have=!done.empty();
        if(have) {
            job=done.front().first;
            bytes.swap(done.front().second);
            done.pop_front();
        }
        LeaveCriticalSection(&lock);
        return have;
    }

private:
    HWND hwnd=nullptr;
    HANDLE thread=nullptr,wake=nullptr;
    HINTERNET internet=nullptr;
    CRITICAL_SECTION lock;
    volatile bool quit=false;
    std::deque<Job> jobs;
    std::set<std::string> pending;
    std::deque<std::pair<Job,std::vector<unsigned char>>> done;

    static DWORD WINAPI entry(LPVOID self) { ((Downloader*)self)->loop(); return 0; }

    static bool readCache(const std::string& path,std::vector<unsigned char>& bytes) {
        WIN32_FILE_ATTRIBUTE_DATA info={};
        if(!GetFileAttributesExA(path.c_str(),GetFileExInfoStandard,&info))return false;
        FILETIME current={};
        GetSystemTimeAsFileTime(&current);
        ULARGE_INTEGER modified={},now={};
        modified.LowPart=info.ftLastWriteTime.dwLowDateTime;
        modified.HighPart=info.ftLastWriteTime.dwHighDateTime;
        now.LowPart=current.dwLowDateTime;
        now.HighPart=current.dwHighDateTime;
        const ULONGLONG week=7ULL*24*60*60*10000000;
        if(now.QuadPart>modified.QuadPart&&now.QuadPart-modified.QuadPart>week)return false;
        std::ifstream input(path,std::ios::binary);
        if(!input)return false;
        bytes.assign(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
        return !bytes.empty();
    }

    bool download(const std::string& url,std::vector<unsigned char>& bytes) {
        if(!internet) {
            internet=InternetOpenA("TrafficRouteLab/1.0 (+https://github.com/SSGMOkitaSouji/Dijkstra-Traffic-Route-Optimize)",
                                   INTERNET_OPEN_TYPE_PRECONFIG,nullptr,nullptr,0);
            if(!internet)return false;
            DWORD timeout=4000;
            InternetSetOptionA(internet,INTERNET_OPTION_CONNECT_TIMEOUT,&timeout,sizeof(timeout));
            InternetSetOptionA(internet,INTERNET_OPTION_SEND_TIMEOUT,&timeout,sizeof(timeout));
            InternetSetOptionA(internet,INTERNET_OPTION_RECEIVE_TIMEOUT,&timeout,sizeof(timeout));
        }
        HINTERNET request=InternetOpenUrlA(internet,url.c_str(),nullptr,0,INTERNET_FLAG_SECURE,0);
        if(!request)return false;
        DWORD code=0,size=sizeof(code),received=0;
        bool ok=HttpQueryInfoA(request,HTTP_QUERY_STATUS_CODE|HTTP_QUERY_FLAG_NUMBER,
                               &code,&size,nullptr)&&code==200;
        unsigned char buffer[8192];
        while(ok&&!quit) {
            if(!InternetReadFile(request,buffer,sizeof(buffer),&received)) { ok=false; break; }
            if(received==0)break;
            bytes.insert(bytes.end(),buffer,buffer+received);
            if(bytes.size()>8*1024*1024)ok=false;
        }
        InternetCloseHandle(request);
        return ok&&!bytes.empty();
    }

    void loop() {
        while(!quit) {
            Job job; bool have=false;
            EnterCriticalSection(&lock);
            if(!jobs.empty()) { job=jobs.front(); jobs.pop_front(); have=true; }
            LeaveCriticalSection(&lock);
            if(!have) { WaitForSingleObject(wake,INFINITE); continue; }
            std::vector<unsigned char> bytes;
            if(!readCache(job.cache,bytes)) {
                bytes.clear();
                if(download(job.url,bytes)) {
                    std::ofstream out(job.cache,std::ios::binary|std::ios::trunc);
                    if(out)out.write((const char*)bytes.data(),(std::streamsize)bytes.size());
                } else bytes.clear();
                if(job.road&&!quit)Sleep(1000); // public OSRM demo: max 1 request/second
            }
            EnterCriticalSection(&lock);
            done.push_back({job,bytes});
            LeaveCriticalSection(&lock);
            PostMessageA(hwnd,WM_NETDATA,0,0);
        }
        if(internet)InternetCloseHandle(internet);
    }
};

class App {
    static const int DESIGN_W=1672, DESIGN_H=941;

    struct Tile {
        IStream* stream=nullptr;
        std::unique_ptr<gp::Image> image;
        ~Tile() { image.reset(); if(stream)stream->Release(); }
    };
    struct Hot { gp::RectF area; std::function<void()> action; };
    enum Mode { Select, AddV, AddE, SetS, SetT };
    enum Align { Left, Center, Right };

    HWND hwnd=nullptr;
    Downloader net;
    std::map<std::string,std::unique_ptr<Tile>> tiles;
    std::map<std::string,std::vector<GeoPoint>> roads;

    Graph graph;
    std::vector<Vertex>& vs=graph.nodes;
    std::vector<Edge>& es=graph.edges;
    std::vector<std::string> names;
    std::vector<State> states;

    int source=-1,target=-1,step=0,first=-1;
    Mode mode=Select;
    int mapId=0;               // preset index, -1 = custom graph
    bool realMap=true;         // false for imported x/y graphs
    double centerLat=10.777,centerLon=106.702,zoom=15;

    bool darkTheme=true,showLegend=true,showTraffic=true,showCosts=false;
    bool stopEarly=false,useTime=false,autoPlay=false;
    int delay=800,tableScroll=0,stepScroll=-1;

    // drag state
    bool pressed=false,moved=false;
    int dragNode=-1;
    double pressX=0,pressY=0,pressCX=0,pressCY=0;

    // road cost prompt
    bool askingWeight=false;
    int pendingU=-1,pendingV=-1;
    std::string weightText,status;

    double W=DESIGN_W,H=DESIGN_H,scale=1;
    std::vector<Hot> hots;
    gp::Graphics* g=nullptr;

    const Theme& th() const { return darkTheme?DARK:LIGHT; }
    void refresh() { if(hwnd)InvalidateRect(hwnd,nullptr,FALSE); }

    // ------------------------------------------------------------------ helpers
    static std::string number(double value,int decimals=1) {
        if(std::isinf(value))return "INF";
        std::ostringstream out;
        out<<std::fixed<<std::setprecision(decimals)<<value;
        std::string s=out.str();
        if(s.find('.')!=std::string::npos) {
            while(s.back()=='0')s.pop_back();
            if(s.back()=='.')s.pop_back();
        }
        return s;
    }
    static std::string nodeName(int id) {
        if(id<26)return std::string(1,(char)('A'+id));
        return std::string(1,(char)('A'+id%26))+std::to_string(id/26);
    }
    std::string placeName(int id) const {
        return id>=0&&id<(int)names.size()?names[id]:"Place "+nodeName(id);
    }
    bool valid(int id) const { return id>=0&&id<(int)vs.size(); }
    std::string unit() const { return !realMap?"":(useTime?" min":" km"); }
    static double speed(int traffic) { return traffic==0?24.0:(traffic==1?16.0:9.0); }
    static unsigned trafficColor(int traffic) { return traffic==0?GREEN:(traffic==1?ORANGE:RED); }

    static double haversine(double lat1,double lon1,double lat2,double lon2) {
        double a=std::pow(std::sin((lat2-lat1)*PI/360),2)+
                 std::cos(lat1*PI/180)*std::cos(lat2*PI/180)*std::pow(std::sin((lon2-lon1)*PI/360),2);
        return 12742.0*std::asin(std::sqrt(a));
    }

    // --------------------------------------------------------------- projection
    static double worldSize(double z) { return 256.0*std::pow(2.0,z); }
    static double worldX(double lon,double z) { return (lon+180.0)/360.0*worldSize(z); }
    static double worldY(double lat,double z) {
        lat=std::max(-85.0,std::min(85.0,lat));
        return (1.0-std::asinh(std::tan(lat*PI/180))/PI)*0.5*worldSize(z);
    }
    static double lonAt(double x,double z) { return x/worldSize(z)*360.0-180.0; }
    static double latAt(double y,double z) {
        return std::atan(std::sinh(PI*(1.0-2.0*y/worldSize(z))))*180.0/PI;
    }
    gp::RectF mapRect() const {
        return gp::RectF(350,(gp::REAL)178,(gp::REAL)(W-704),(gp::REAL)(H-178-27));
    }
    gp::PointF project(double lat,double lon) const {
        gp::RectF m=mapRect();
        return gp::PointF((gp::REAL)(m.X+m.Width/2+worldX(lon,zoom)-worldX(centerLon,zoom)),
                          (gp::REAL)(m.Y+m.Height/2+worldY(lat,zoom)-worldY(centerLat,zoom)));
    }
    void unproject(double x,double y,double& lat,double& lon) const {
        gp::RectF m=mapRect();
        lon=lonAt(worldX(centerLon,zoom)+x-m.X-m.Width/2,zoom);
        lat=latAt(worldY(centerLat,zoom)+y-m.Y-m.Height/2,zoom);
    }
    // Zoom and centre so every place sits clear of the toolbar, legend and stats bar.
    void fitView() {
        if(vs.empty())return;
        double minX=1e18,minY=1e18,maxX=-1e18,maxY=-1e18;
        for(const auto& v:vs) {
            double x=worldX(v.lon,0),y=worldY(v.lat,0);
            minX=std::min(minX,x); maxX=std::max(maxX,x);
            minY=std::min(minY,y); maxY=std::max(maxY,y);
        }
        gp::RectF m=mapRect();
        const double padL=110,padR=200,padT=45,padB=225;
        double k=std::min((m.Width-padL-padR)/std::max(maxX-minX,1e-9),
                          (m.Height-padT-padB)/std::max(maxY-minY,1e-9));
        zoom=std::max(10.0,std::min(17.0,std::log2(k)));
        double s=std::pow(2.0,zoom);
        double cx=(minX+maxX)/2*s+(padR-padL)/2,cy=(minY+maxY)/2*s+(padB-padT)/2;
        centerLon=lonAt(cx,zoom); centerLat=latAt(cy,zoom);
    }
    void zoomBy(double delta,double x,double y) {
        double lat,lon; unproject(x,y,lat,lon);
        double next=std::max(10.0,std::min(18.0,zoom+delta));
        gp::RectF m=mapRect();
        double cx=worldX(lon,next)-(x-m.X-m.Width/2),cy=worldY(lat,next)-(y-m.Y-m.Height/2);
        zoom=next; centerLon=lonAt(cx,zoom); centerLat=latAt(cy,zoom);
        refresh();
    }

    // -------------------------------------------------------------- algorithm
    double edgeCost(const Edge& e) const {
        return useTime&&realMap?e.w/speed(e.traffic)*60.0:e.w;
    }
    void resetAlgo() { states.clear(); step=0; autoPlay=false; stepScroll=-1; }

    void runDijkstra(bool showFinal=true) {
        if(!valid(source)||!valid(target)) { status="Set both start and target first."; return; }
        std::vector<Edge> weighted=es;
        for(auto& e:weighted)e.w=edgeCost(e);
        resetAlgo();
        states=calculateDijkstra((int)vs.size(),weighted,source,target,stopEarly);
        step=showFinal?(int)states.size()-1:0;
        status.clear();
    }
    bool finished() const { return !states.empty()&&step==(int)states.size()-1; }
    std::vector<int> path() const {
        std::vector<int> p;
        if(states.empty()||!valid(target)||std::isinf(states.back().d[target]))return p;
        for(int x=target;x!=-1;x=states.back().parent[x])p.push_back(x);
        std::reverse(p.begin(),p.end());
        if(p.empty()||p.front()!=source)p.clear();
        return p;
    }
    int edgeIndex(int u,int v) const {
        for(int i=0;i<(int)es.size();++i)
            if((es[i].u==u&&es[i].v==v)||(es[i].u==v&&es[i].v==u))return i;
        return -1;
    }
    // Distance (km or raw cost) and travel time of the found route.
    void routeTotals(const std::vector<int>& p,double& km,double& minutes) const {
        km=0; minutes=0;
        for(size_t i=1;i<p.size();++i) {
            int k=edgeIndex(p[i-1],p[i]);
            if(k<0)continue;
            km+=es[k].w;
            minutes+=es[k].w/speed(es[k].traffic)*60.0;
        }
    }
    // Indexes of the states where a place is settled (state 0 = initialise).
    std::vector<int> visitStates() const {
        std::vector<int> out;
        for(int i=0;i<(int)states.size();++i)
            if(i==0||(states[i].message.rfind("Visit",0)==0&&states[i].current!=source))out.push_back(i);
        return out;
    }

    // ------------------------------------------------------------- road shapes
    std::string roadKey(const Edge& e) const {
        std::ostringstream out;
        out<<std::fixed<<std::setprecision(5)<<vs[e.u].lon<<','<<vs[e.u].lat<<';'
           <<vs[e.v].lon<<','<<vs[e.v].lat;
        return out.str();
    }
    static bool parseRouteGeometry(const std::string& json,std::vector<GeoPoint>& points) {
        size_t key=json.find("\"coordinates\"");
        if(key==std::string::npos)return false;
        const char* c=json.c_str()+key;
        while(*c&&*c!='[')++c;
        if(!*c)return false;
        ++c;
        while(*c) {
            while(*c==' '||*c==','||*c=='\n'||*c=='\r'||*c=='\t')++c;
            if(*c!='[')break;
            char* end=nullptr;
            double lon=std::strtod(++c,&end);
            if(end==c)return false;
            c=end;
            while(*c==' '||*c==',')++c;
            double lat=std::strtod(c,&end);
            if(end==c)return false;
            c=end;
            while(*c&&*c!=']')++c;
            if(!*c)return false;
            ++c;
            points.push_back({lat,lon});
        }
        return points.size()>=2;
    }
    std::vector<gp::PointF> edgeShape(const Edge& e) {
        std::vector<gp::PointF> shape;
        shape.push_back(project(vs[e.u].lat,vs[e.u].lon));
        if(realMap) {
            std::string key=roadKey(e);
            auto found=roads.find(key);
            if(found==roads.end()) {
                size_t hash=std::hash<std::string>()(key);
                net.request({key,"https://router.project-osrm.org/route/v1/driving/"+key+
                             "?overview=full&geometries=geojson&steps=false",
                             "data\\routes\\"+std::to_string((unsigned long long)hash)+".json",true});
            } else for(const auto& p:found->second)shape.push_back(project(p.lat,p.lon));
        }
        shape.push_back(project(vs[e.v].lat,vs[e.v].lon));
        return shape;
    }
    void receiveData() {
        Downloader::Job job; std::vector<unsigned char> bytes;
        while(net.take(job,bytes)) {
            if(bytes.empty()) {
                if(!job.road)status="Map tiles unavailable - check the Internet connection.";
                continue;
            }
            if(job.road) {
                std::vector<GeoPoint> points;
                if(!parseRouteGeometry(std::string(bytes.begin(),bytes.end()),points))continue;
                // One-way detours much longer than the hop look wrong: keep a straight line.
                double length=0;
                for(size_t i=1;i<points.size();++i)
                    length+=haversine(points[i-1].lat,points[i-1].lon,points[i].lat,points[i].lon);
                double direct=haversine(points.front().lat,points.front().lon,
                                        points.back().lat,points.back().lon);
                if(length<=direct*2.2+0.3)roads[job.key]=points;
                else roads[job.key]={};
                continue;
            }
            HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,bytes.size());
            if(!memory)continue;
            std::memcpy(GlobalLock(memory),bytes.data(),bytes.size());
            GlobalUnlock(memory);
            std::unique_ptr<Tile> tile(new Tile);
            if(FAILED(CreateStreamOnHGlobal(memory,TRUE,&tile->stream))) { GlobalFree(memory); continue; }
            tile->image.reset(gp::Image::FromStream(tile->stream,FALSE));
            if(!tile->image||tile->image->GetLastStatus()!=gp::Ok)continue;
            if(tiles.size()>400)tiles.clear();
            tiles[job.key]=std::move(tile);
        }
        refresh();
    }

    // ------------------------------------------------------------- primitives
    static void roundPath(gp::GraphicsPath& path,const gp::RectF& r,float radius) {
        float d=std::min(radius*2,std::min(r.Width,r.Height));
        path.AddArc(r.X,r.Y,d,d,180,90);
        path.AddArc(r.GetRight()-d,r.Y,d,d,270,90);
        path.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0,90);
        path.AddArc(r.X,r.GetBottom()-d,d,d,90,90);
        path.CloseFigure();
    }
    void box(float x,float y,float w,float h,gp::Color fill,gp::Color border,float radius=8,float line=1) {
        gp::GraphicsPath path; roundPath(path,gp::RectF(x,y,w,h),radius);
        gp::SolidBrush brush(fill); g->FillPath(&brush,&path);
        if(border.GetA()) { gp::Pen pen(border,line); g->DrawPath(&pen,&path); }
    }
    void panel(float x,float y,float w,float h) { box(x,y,w,h,rgb(th().panel),rgb(th().border),9); }
    void circle(float cx,float cy,float r,gp::Color fill,gp::Color border=gp::Color(0,0,0,0),float line=1) {
        gp::SolidBrush brush(fill); g->FillEllipse(&brush,cx-r,cy-r,r*2,r*2);
        if(border.GetA()) { gp::Pen pen(border,line); g->DrawEllipse(&pen,cx-r,cy-r,r*2,r*2); }
    }
    void line(float x1,float y1,float x2,float y2,gp::Color color,float width=1.5f) {
        gp::Pen pen(color,width);
        pen.SetStartCap(gp::LineCapRound); pen.SetEndCap(gp::LineCapRound);
        g->DrawLine(&pen,x1,y1,x2,y2);
    }
    void polyline(const std::vector<gp::PointF>& pts,gp::Color color,float width) {
        gp::Pen pen(color,width);
        pen.SetLineJoin(gp::LineJoinRound);
        pen.SetStartCap(gp::LineCapRound); pen.SetEndCap(gp::LineCapRound);
        g->DrawLines(&pen,pts.data(),(int)pts.size());
    }
    float text(const std::string& value,float x,float y,float size,gp::Color color,
               bool bold=false,Align align=Left,float maxWidth=0) {
        std::wstring wide=toWide(value);
        gp::FontFamily segoe(L"Segoe UI");
        const gp::FontFamily* family=segoe.IsAvailable()?&segoe:gp::FontFamily::GenericSansSerif();
        gp::Font font(family,size,bold?gp::FontStyleBold:gp::FontStyleRegular,gp::UnitPixel);
        gp::StringFormat format(gp::StringFormat::GenericTypographic());
        format.SetFormatFlags(gp::StringFormatFlagsNoWrap|gp::StringFormatFlagsMeasureTrailingSpaces);
        format.SetTrimming(gp::StringTrimmingEllipsisCharacter);
        gp::RectF measured;
        g->MeasureString(wide.c_str(),-1,&font,gp::PointF(0,0),&format,&measured);
        float width=measured.Width+1;
        std::unique_ptr<gp::Font> smaller;
        if(maxWidth>0&&width>maxWidth) {   // shrink a little before cutting off
            float fitted=size*std::max(0.8f,maxWidth/width);
            smaller.reset(new gp::Font(family,fitted,bold?gp::FontStyleBold:gp::FontStyleRegular,gp::UnitPixel));
            width=std::min(maxWidth,width*fitted/size+1);
        }
        float left=align==Left?x:(align==Center?x-width/2:x-width);
        gp::SolidBrush brush(color);
        g->DrawString(wide.c_str(),-1,smaller?smaller.get():&font,gp::RectF(left,y,width,size*1.6f),&format,&brush);
        return width;
    }
    void hot(float x,float y,float w,float h,std::function<void()> action) {
        hots.push_back({gp::RectF(x,y,w,h),std::move(action)});
    }
    gp::Color ink(int a=255) const { return rgb(th().text,a); }
    gp::Color dim() const { return rgb(th().muted); }

    void flag(float x,float y,unsigned color) {
        line(x,y,x,y+18,rgb(color),2);
        gp::PointF p[]={{x+1,y},{x+15,y+3},{x+10,y+6},{x+15,y+11},{x+1,y+9}};
        gp::SolidBrush b(rgb(color)); g->FillPolygon(&b,p,5);
    }
    void pin(float x,float y,unsigned color) {
        gp::Pen pen(rgb(color),2);
        g->DrawArc(&pen,x-9,y-10,18.0f,18.0f,150,240);
        line(x-8,y+3,x,y+13,rgb(color),2); line(x+8,y+3,x,y+13,rgb(color),2);
        circle(x,y-1,3,rgb(color));
    }

    // ----------------------------------------------------------------- menus
    int popup(const std::vector<std::string>& items,float x,float y,int checked=-1) {
        HMENU menu=CreatePopupMenu();
        for(int i=0;i<(int)items.size();++i) {
            if(items[i]=="-")AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            else AppendMenuW(menu,MF_STRING|(i==checked?MF_CHECKED:0),(UINT_PTR)i+1,toWide(items[i]).c_str());
        }
        POINT p={(LONG)(x*scale),(LONG)(y*scale)};
        ClientToScreen(hwnd,&p);
        int chosen=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,hwnd,nullptr);
        DestroyMenu(menu);
        return chosen-1;
    }
    void choosePlace(bool isSource,float x,float y) {
        std::vector<std::string> items;
        for(int i=0;i<(int)vs.size();++i)items.push_back(nodeName(i)+"  -  "+placeName(i));
        if(items.empty()) { status="Add places first."; return; }
        int k=popup(items,x,y,isSource?source:target);
        if(k<0)return;
        (isSource?source:target)=k;
        runDijkstra();
    }
    void settingsMenu() {
        auto check=[](bool on,const std::string& s) { return (on?"[x]  ":"[  ]  ")+s; };
        int k=popup({"Import graph...\tCtrl+O","Save graph\tCtrl+S","-",
                     check(showLegend,"Show legend"),check(showTraffic,"Color roads by traffic"),
                     check(showCosts,"Show road costs"),"-",
                     check(delay==1500,"Auto speed: slow"),check(delay==800,"Auto speed: normal"),
                     check(delay==350,"Auto speed: fast"),"-","Reload current preset"},
                    (float)W-300,66);
        if(k==0)importGraph();
        else if(k==1)save();
        else if(k==3)showLegend=!showLegend;
        else if(k==4)showTraffic=!showTraffic;
        else if(k==5)showCosts=!showCosts;
        else if(k>=7&&k<=9) { delay=k==7?1500:(k==8?800:350); SetTimer(hwnd,1,delay,nullptr); }
        else if(k==11)loadMap(mapId<0?0:mapId);
    }

    // ------------------------------------------------------------ playback
    void stepForward() {
        if(states.empty()||finished())runDijkstra(false);
        else ++step;
        stepScroll=-1;
    }
    void toggleAuto() {
        if(autoPlay) { autoPlay=false; return; }
        if(states.empty()||finished())runDijkstra(false);
        autoPlay=!states.empty();
    }

    // ------------------------------------------------------------ editing
    void makeCustom() { mapId=-1; }
    void clearAll() {
        vs.clear(); es.clear(); names.clear(); source=target=first=-1;
        makeCustom(); resetAlgo(); mode=AddV; realMap=true;
        status="Cleared. Click the map to add places.";
    }
    void addPlace(double x,double y) {
        if(vs.size()>=200) { status="Maximum 200 places."; return; }
        double lat,lon; unproject(x,y,lat,lon);
        int id=(int)vs.size();
        while((int)names.size()<id)names.push_back("Place "+nodeName((int)names.size()));
        vs.push_back({id,0,0,lat,lon});
        names.push_back("Place "+nodeName(id));
        if(source<0)source=id; else target=id;
        makeCustom(); resetAlgo();
        status="Added place "+nodeName(id)+".";
    }
    void removePlace(int i) {
        es.erase(std::remove_if(es.begin(),es.end(),[&](const Edge& e){return e.u==i||e.v==i;}),es.end());
        for(auto& e:es) { if(e.u>i)--e.u; if(e.v>i)--e.v; }
        vs.erase(vs.begin()+i);
        if(i<(int)names.size())names.erase(names.begin()+i);
        for(int k=0;k<(int)vs.size();++k)vs[k].id=k;
        if(source==i)source=-1; else if(source>i)--source;
        if(target==i)target=-1; else if(target>i)--target;
        first=-1; makeCustom(); resetAlgo(); status="Place deleted.";
    }
    void placeClicked(int i) {
        if(mode==AddE) {
            if(first<0) { first=i; status="Now choose the second place."; return; }
            if(first==i||edgeIndex(first,i)>=0) { status="Invalid or duplicate road."; first=-1; return; }
            pendingU=first; pendingV=i; first=-1; askingWeight=true;
            weightText=realMap?number(haversine(vs[pendingU].lat,vs[pendingU].lon,
                                                vs[pendingV].lat,vs[pendingV].lon),2):"1";
            status.clear();
        } else if(mode==SetT) { target=i; mode=Select; runDijkstra(); }
        else if(mode==SetS) { source=i; mode=Select; runDijkstra(); }
        else { target=i; runDijkstra(); }
    }
    void confirmWeight() {
        try {
            size_t used=0; double w=std::stod(weightText,&used);
            if(used!=weightText.size()||w<0||!std::isfinite(w))throw std::invalid_argument("w");
            es.push_back({pendingU,pendingV,w,1});
            askingWeight=false; makeCustom(); resetAlgo(); status="Road added.";
        } catch(const std::exception&) { status="Enter a valid non-negative number."; }
    }

    // ------------------------------------------------------------ files
    static std::string trim(const std::string& value) {
        size_t first=value.find_first_not_of(" \t\r\n");
        if(first==std::string::npos)return "";
        size_t last=value.find_last_not_of(" \t\r\n");
        return value.substr(first,last-first+1);
    }

    static bool parseCsvRow(const std::string& line,std::vector<std::string>& fields) {
        fields.clear();
        std::string field;
        bool quoted=false,quoteClosed=false;
        for(size_t i=0;i<line.size();++i) {
            char ch=line[i];
            if(quoted) {
                if(ch=='"') {
                    if(i+1<line.size()&&line[i+1]=='"') { field+='"'; ++i; }
                    else { quoted=false; quoteClosed=true; }
                } else field+=ch;
            } else if(ch==',') {
                fields.push_back(trim(field)); field.clear(); quoteClosed=false;
            } else if(ch=='"'&&!quoteClosed&&trim(field).empty()) {
                field.clear(); quoted=true;
            } else if(quoteClosed&&!std::isspace((unsigned char)ch)) {
                return false;
            } else field+=ch;
        }
        if(quoted)return false;
        fields.push_back(trim(field));
        return true;
    }

    static bool parseInteger(const std::string& value,int& result) {
        std::istringstream input(value);
        input>>result;
        if(!input)return false;
        input>>std::ws;
        return input.eof();
    }

    static bool isCsvHeader(const std::vector<std::string>& fields) {
        if(fields.size()!=3)return false;
        auto lower=[](std::string value) {
            for(char& ch:value)ch=(char)std::tolower((unsigned char)ch);
            return value;
        };
        std::string from=lower(fields[0]),to=lower(fields[1]),weight=lower(fields[2]);
        bool validFrom=from=="from"||from=="source"||from=="u";
        bool validTo=to=="to"||to=="target"||to=="v";
        return validFrom&&validTo&&(weight=="weight"||weight=="cost");
    }

    static std::string fileDialogPath(HWND owner) {
        char filePath[MAX_PATH]={};
        OPENFILENAMEA dialog={};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=owner;
        dialog.lpstrFilter="Graph data (*.txt;*.csv)\0*.txt;*.csv\0All files (*.*)\0*.*\0";
        dialog.lpstrFile=filePath;
        dialog.nMaxFile=MAX_PATH;
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY|OFN_NOCHANGEDIR;
        return GetOpenFileNameA(&dialog)?filePath:"";
    }
    void importGraph() {
        std::string chosen=fileDialogPath(hwnd);
        if(!chosen.empty())load(chosen);
    }

    // TXT keeps the original format; an optional "GEO" block restores map positions.
    void save() {
        std::ofstream f("data/graph.txt");
        if(!f) { status="Cannot write data/graph.txt."; return; }
        double minX=1e18,minY=1e18,maxX=-1e18,maxY=-1e18;
        for(const auto& v:vs) {
            double x=worldX(v.lon,15),y=worldY(v.lat,15);
            minX=std::min(minX,x); maxX=std::max(maxX,x);
            minY=std::min(minY,y); maxY=std::max(maxY,y);
        }
        double k=std::min(960.0/std::max(maxX-minX,1.0),640.0/std::max(maxY-minY,1.0));
        f<<vs.size()<<'\n';
        for(const auto& v:vs)
            f<<(int)(40+(worldX(v.lon,15)-minX)*k)<<' '<<(int)(110+(worldY(v.lat,15)-minY)*k)<<'\n';
        f<<es.size()<<'\n';
        for(const auto& e:es)f<<e.u<<' '<<e.v<<' '<<e.w<<'\n';
        f<<source<<' '<<target<<'\n';
        if(realMap) {
            f<<"GEO\n"<<std::setprecision(10);
            for(int i=0;i<(int)vs.size();++i)
                f<<vs[i].lat<<' '<<vs[i].lon<<' '<<placeName(i)<<'\n';
            for(const auto& e:es)f<<e.traffic<<'\n';
        }
        status="Saved to data/graph.txt.";
    }

    // Imported graphs have screen coordinates only: place them on a blank canvas.
    void showImported(std::vector<Vertex> nodes,std::vector<Edge> edges,int s,int t,
                      const std::string& message) {
        double cx=worldX(106.70,15),cy=worldY(10.78,15);
        for(auto& v:nodes) {
            v.lon=lonAt(cx+v.x-525,15); v.lat=latAt(cy+v.y-450,15);
        }
        vs=std::move(nodes); es=std::move(edges); names.clear();
        for(int i=0;i<(int)vs.size();++i)names.push_back("Place "+nodeName(i));
        source=s; target=t; first=-1; mapId=-1; realMap=false; useTime=false; mode=Select;
        fitView(); resetAlgo(); runDijkstra();
        status=message;
    }

    void load(const std::string& filePath) {
        std::ifstream f(filePath);
        if(!f) { status="Cannot open the file."; return; }
        std::string extension;
        size_t dot=filePath.find_last_of('.');
        if(dot!=std::string::npos) {
            extension=filePath.substr(dot);
            for(char& ch:extension)ch=(char)std::tolower((unsigned char)ch);
        }
        if(extension==".csv") {
            std::vector<Edge> ne;
            std::vector<std::string> fields;
            std::string line;
            int maxId=-1,lineNumber=0;
            bool sawData=false;
            while(std::getline(f,line)) {
                ++lineNumber;
                std::string bad="Invalid CSV data on line "+std::to_string(lineNumber)+".";
                if(lineNumber==1&&line.rfind("\xEF\xBB\xBF",0)==0)line.erase(0,3);
                std::string row=trim(line);
                if(row.empty()||row[0]=='#')continue;
                if(!parseCsvRow(row,fields)) { status=bad; return; }
                if(!sawData&&isCsvHeader(fields)) { sawData=true; continue; }
                int u,v; double w; size_t used=0;
                if(fields.size()!=3||!parseInteger(fields[0],u)||!parseInteger(fields[1],v)) {
                    status=bad; return;
                }
                try { w=std::stod(fields[2],&used); }
                catch(const std::exception&) { status=bad; return; }
                if(used!=fields[2].size()||u<0||v<0||u>=200||v>=200||u==v||w<0||
                   !std::isfinite(w)||ne.size()>=2000) { status=bad; return; }
                for(const auto& e:ne)
                    if((e.u==u&&e.v==v)||(e.u==v&&e.v==u)) { status="Duplicate road. "+bad; return; }
                maxId=std::max(maxId,std::max(u,v));
                ne.push_back({u,v,w,1});
                sawData=true;
            }
            if(ne.empty()) { status="CSV file contains no roads."; return; }
            std::vector<Vertex> nv;
            int n=maxId+1;
            for(int i=0;i<n;++i) {
                double angle=-PI/2+2*PI*i/n;
                nv.push_back({i,(int)std::lround(525+300*std::cos(angle)),
                                (int)std::lround(450+300*std::sin(angle))});
            }
            showImported(nv,ne,0,n-1,"Imported CSV edge list.");
            return;
        }
        int n,m,s,t;
        if(!(f>>n)||n<0||n>200) { status="Invalid graph file."; return; }
        std::vector<Vertex> nv;
        for(int i=0;i<n;++i) {
            int x,y;
            if(!(f>>x>>y)) { status="Invalid vertex data."; return; }
            nv.push_back({i,x,y});
        }
        if(!(f>>m)||m<0||m>2000) { status="Invalid edge count."; return; }
        std::vector<Edge> ne;
        for(int i=0;i<m;++i) {
            int u,v; double w;
            if(!(f>>u>>v>>w)||u<0||v<0||u>=n||v>=n||u==v||w<0||!std::isfinite(w)) {
                status="Invalid edge data."; return;
            }
            ne.push_back({u,v,w,1});
        }
        if(!(f>>s>>t)||s<-1||s>=n||t<-1||t>=n) { status="Invalid source/target."; return; }
        std::string tag;
        if(f>>tag&&tag=="GEO") {
            std::vector<std::string> saved;
            for(auto& v:nv) {
                std::string name;
                if(!(f>>v.lat>>v.lon)) { status="Invalid map data."; return; }
                std::getline(f,name);
                saved.push_back(trim(name));
            }
            for(auto& e:ne)if(!(f>>e.traffic)||e.traffic<0||e.traffic>2)e.traffic=1;
            vs=nv; es=ne; names=saved; source=s; target=t; first=-1; mapId=-1; realMap=true;
            mode=Select; fitView(); resetAlgo(); runDijkstra();
            status="Loaded saved map graph.";
            return;
        }
        showImported(nv,ne,s,t,"Imported text graph.");
    }

    void loadMap(int k) {
        MapPreset preset;
        if(!getMapPreset(k,preset))return;
        graph=std::move(preset.graph);
        names=std::move(preset.names);
        centerLat=preset.centerLat; centerLon=preset.centerLon; zoom=preset.zoom;
        mapId=k; realMap=true; source=0; target=(int)vs.size()-1;
        first=-1; mode=Select; askingWeight=false; tableScroll=0;
        net.retry();
        fitView();
        runDijkstra();
    }

#include "ui_draw.inc"
#include "ui_events.inc"
};

App* App::self=nullptr;

LRESULT CALLBACK App::WindowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    return self?self->proc(h,msg,wp,lp):DefWindowProcW(h,msg,wp,lp);
}

} // namespace

int runDijkstraVisualizer() {
    SetProcessDPIAware();
    gp::GdiplusStartupInput input;
    ULONG_PTR token=0;
    if(gp::GdiplusStartup(&token,&input,nullptr)!=gp::Ok)return 1;
    {
        App app;
        app.run();
    }
    gp::GdiplusShutdown(token);
    return 0;
}
