#include <windows.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <queue>
#include <sstream>
#include <string>
#include <vector>
#include <direct.h>

struct Vertex { int id, x, y; };
struct Edge { int u, v; double w; };
struct State {
    std::vector<double> d;
    std::vector<int> parent;
    std::vector<bool> done;
    int current = -1;
    std::string message;
};

class App {
    static const int W = 1200, H = 760, TOP = 112, R = 22;
    HWND hwnd = nullptr;
    std::vector<Vertex> vs;
    std::vector<Edge> es;
    std::vector<State> states;
    int source = -1, target = -1, step = 0, first = -1, drag = -1;
    int pendingU = -1, pendingV = -1;
    enum Mode { Select, AddV, AddE, SetS, SetT, Delete } mode = Select;
    bool autoPlay = false, enteringWeight = false;
    std::string weightText, status = "Choose Add vertex and click in the canvas.";

    static const COLORREF BG = RGB(24,29,40);
    static const COLORREF PANEL = RGB(35,43,57);
    static const COLORREF CYAN = RGB(65,190,220);
    static const COLORREF GREEN = RGB(70,205,130);
    static const COLORREF ORANGE = RGB(245,170,65);
    static const COLORREF RED = RGB(235,90,90);
    static const COLORREF WHITE = RGB(245,245,245);
    static const COLORREF GREY = RGB(115,130,150);
    static const COLORREF BLUE = RGB(65,83,110);
    static const COLORREF PURPLE = RGB(120,100,170);

    void text(HDC dc, const std::string& s, int x, int y, COLORREF c = WHITE) {
        SetTextColor(dc, c);
        SetBkMode(dc, TRANSPARENT);
        TextOutA(dc, x, y, s.c_str(), (int)s.size());
    }

    void button(HDC dc, int x, int y, int w, const char* label, bool active = false) {
        HBRUSH brush = CreateSolidBrush(active ? RGB(50,110,135) : RGB(54,65,83));
        RECT r = {x,y,x+w,y+34};
        FillRect(dc, &r, brush);
        DeleteObject(brush);
        HPEN pen = CreatePen(PS_SOLID, 1, CYAN);
        HGDIOBJ old = SelectObject(dc, pen);
        Rectangle(dc, x, y, x+w, y+34);
        SelectObject(dc, old);
        DeleteObject(pen);
        text(dc, label, x+8, y+10, WHITE);
    }

    int hit(int x, int y) const {
        for (int i=(int)vs.size()-1;i>=0;--i)
            if (std::hypot((double)x-vs[i].x,(double)y-vs[i].y)<=R) return i;
        return -1;
    }

    bool edgeExists(int u, int v) const {
        for (const auto& e:es)
            if ((e.u==u&&e.v==v)||(e.u==v&&e.v==u)) return true;
        return false;
    }

    void resetAlgo() { states.clear(); step=0; autoPlay=false; }

    std::vector<int> path() const {
        std::vector<int> p;
        if (states.empty()||target<0||target>=((int)vs.size())||
            std::isinf(states.back().d[target])) return p;
        for (int x=target;x!=-1;x=states.back().parent[x]) p.push_back(x);
        std::reverse(p.begin(),p.end());
        if (p.empty()||p.front()!=source) p.clear();
        return p;
    }

    bool onPath(int u, int v) const {
        auto p=path();
        for (size_t i=1;i<p.size();++i)
            if ((p[i-1]==u&&p[i]==v)||(p[i-1]==v&&p[i]==u)) return true;
        return false;
    }

    void runDijkstra() {
        if (source<0||target<0||source>=((int)vs.size())||target>=((int)vs.size())) {
            status="Set both start and target first."; return;
        }
        resetAlgo();
        const double INF=std::numeric_limits<double>::infinity();
        int n=(int)vs.size();
        std::vector<std::vector<std::pair<int,double>>> adj(n);
        for (const auto& e:es) {
            adj[e.u].push_back({e.v,e.w});
            adj[e.v].push_back({e.u,e.w});
        }
        State s;
        s.d.assign(n,INF); s.parent.assign(n,-1); s.done.assign(n,false);
        s.d[source]=0; s.message="Initialize: distance(start)=0; all others=INF.";
        states.push_back(s);
        using P=std::pair<double,int>;
        std::priority_queue<P,std::vector<P>,std::greater<P>> q;
        q.push({0,source});
        while (!q.empty()) {
            auto [du,u]=q.top(); q.pop();
            if (s.done[u]||du>s.d[u]) continue;
            s.done[u]=true; s.current=u;
            s.message="Visit vertex "+std::to_string(u)+".";
            states.push_back(s);
            for (auto [v,w]:adj[u]) {
                if (!s.done[v]&&s.d[u]+w<s.d[v]) {
                    s.d[v]=s.d[u]+w; s.parent[v]=u; q.push({s.d[v],v});
                    s.current=u;
                    s.message="Relax edge "+std::to_string(u)+" -> "+std::to_string(v)+
                               "; distance("+std::to_string(v)+") = "+std::to_string(s.d[v])+".";
                    states.push_back(s);
                }
            }
        }
        s.current=-1;
        s.message=std::isinf(s.d[target])?"Finished: target is unreachable.":"Finished: shortest path found.";
        states.push_back(s); step=0;
        status="Algorithm ready. Use Step or Auto.";
        InvalidateRect(hwnd,nullptr,FALSE);
    }

    void save() {
        _mkdir("data");
        std::ofstream f("data/graph.txt");
        if (!f) { status="Cannot write data/graph.txt."; return; }
        f<<vs.size()<<'\n';
        for (const auto& v:vs) f<<v.x<<' '<<v.y<<'\n';
        f<<es.size()<<'\n';
        for (const auto& e:es) f<<e.u<<' '<<e.v<<' '<<e.w<<'\n';
        f<<source<<' '<<target<<'\n';
        status="Saved to data/graph.txt.";
    }

    void load() {
        std::ifstream f("data/graph.txt");
        int n,m;
        if (!f||(f>>n).fail()||n<0||n>200) { status="Cannot load or invalid graph file."; return; }
        std::vector<Vertex> nv;
        for (int i=0;i<n;++i) {
            int x,y;
            if (!(f>>x>>y)||x<R||x>W-R||y<TOP+R||y>H-65) { status="Invalid vertex data."; return; }
            nv.push_back({i,x,y});
        }
        if (!(f>>m)||m<0||m>2000) { status="Invalid edge count."; return; }
        std::vector<Edge> ne;
        for (int i=0;i<m;++i) {
            int u,v; double w;
            if (!(f>>u>>v>>w)||u<0||v<0||u>=n||v>=n||u==v||w<0||!std::isfinite(w)) {
                status="Invalid edge data."; return;
            }
            bool duplicate=false;
            for (const auto& e:ne)
                if ((e.u==u&&e.v==v)||(e.u==v&&e.v==u)){duplicate=true;break;}
            if (duplicate) { status="Duplicate edge data."; return; }
            ne.push_back({u,v,w});
        }
        int s,t;
        if (!(f>>s>>t)||s<-1||s>=n||t<-1||t>=n) { status="Invalid source/target."; return; }
        vs=nv; es=ne; source=s; target=t; first=-1; resetAlgo();
        status="Loaded data/graph.txt.";
    }

    void draw(HDC dc) {
        HBRUSH bg=CreateSolidBrush(BG);
        RECT full={0,0,W,H};
        FillRect(dc,&full,bg); DeleteObject(bg);

        for (const auto& e:es) {
            int ax=vs[e.u].x,ay=vs[e.u].y,bx=vs[e.v].x,by=vs[e.v].y;
            double dx=bx-ax,dy=by-ay,len=std::hypot(dx,dy); if (len<1) continue;
            double ux=dx/len,uy=dy/len;
            bool highlight=onPath(e.u,e.v);
            HPEN pen=CreatePen(PS_SOLID,highlight?3:1,highlight?GREEN:GREY);
            HGDIOBJ old=SelectObject(dc,pen);
            MoveToEx(dc,(int)(ax+ux*R),(int)(ay+uy*R),nullptr);
            LineTo(dc,(int)(bx-ux*R),(int)(by-uy*R));
            SelectObject(dc,old); DeleteObject(pen);

            int mx=(ax+bx)/2,my=(ay+by)/2;
            HBRUSH panel=CreateSolidBrush(PANEL);
            HBRUSH oldb=(HBRUSH)SelectObject(dc,panel);
            Ellipse(dc,mx-16,my-12,mx+16,my+12);
            SelectObject(dc,oldb); DeleteObject(panel);
            std::ostringstream os; os<<e.w;
            text(dc,os.str(),mx-10,my-5,WHITE);
        }

        const State* cur=states.empty()?nullptr:&states[step];
        for (int i=0;i<(int)vs.size();++i) {
            COLORREF c=BLUE;
            if (cur&&cur->done[i]) c=PURPLE;
            if (cur&&cur->current==i) c=ORANGE;
            if (i==source) c=GREEN;
            if (i==target) c=RED;
            HBRUSH brush=CreateSolidBrush(c);
            HBRUSH old=(HBRUSH)SelectObject(dc,brush);
            HPEN pen=CreatePen(PS_SOLID,1,WHITE);
            HGDIOBJ oldp=SelectObject(dc,pen);
            Ellipse(dc,vs[i].x-R,vs[i].y-R,vs[i].x+R,vs[i].y+R);
            SelectObject(dc,oldp); DeleteObject(pen);
            SelectObject(dc,old); DeleteObject(brush);
            text(dc,std::to_string(i),vs[i].x-4,vs[i].y-7,WHITE);
            if (cur) {
                std::string ds;
                if (std::isinf(cur->d[i])) ds="INF";
                else {
                    std::ostringstream o;
                    o<<std::fixed<<std::setprecision(1)<<cur->d[i];
                    ds=o.str();
                }
                text(dc,"d="+ds,vs[i].x-18,vs[i].y+27,CYAN);
            }
        }

        HBRUSH panel=CreateSolidBrush(PANEL);
        RECT tr={0,0,W,TOP}; FillRect(dc,&tr,panel);
        DeleteObject(panel);
        button(dc,12,10,105,"Add vertex",mode==AddV);
        button(dc,125,10,95,"Add edge",mode==AddE);
        button(dc,228,10,95,"Set start",mode==SetS);
        button(dc,331,10,95,"Set target",mode==SetT);
        button(dc,434,10,80,"Delete",mode==Delete);
        button(dc,522,10,80,"Select",mode==Select);
        button(dc,12,55,75,"Run");
        button(dc,95,55,75,"Step");
        button(dc,178,55,75,"Auto");
        button(dc,261,55,75,"Reset");
        button(dc,344,55,75,"Save");
        button(dc,427,55,75,"Load");
        text(dc,"Dijkstra Visualizer | Win32 GDI | Undirected weighted graph",620,15,CYAN);
        text(dc,status,620,42,WHITE);
        text(dc,"Vertices: "+std::to_string(vs.size())+"  Edges: "+std::to_string(es.size())+
             "  Start: "+(source<0?"-":std::to_string(source))+
             "  Target: "+(target<0?"-":std::to_string(target)),620,70,WHITE);
        if (enteringWeight) text(dc,"Weight: "+weightText+" (Enter to confirm, Esc to cancel)",530,91,ORANGE);

        if (cur) {
            panel=CreateSolidBrush(PANEL);
            RECT br={0,704,W,H}; FillRect(dc,&br,panel); DeleteObject(panel);
            text(dc,"Step "+std::to_string(step+1)+"/"+std::to_string(states.size())+" | "+cur->message,12,716,WHITE);
            if (step==(int)states.size()-1&&!path().empty()) {
                std::ostringstream out; out<<"Path: "; auto p=path();
                for (size_t i=0;i<p.size();++i) { if(i) out<<" -> "; out<<p[i]; }
                out<<" | Total: "<<cur->d[target];
                text(dc,out.str(),12,684,GREEN);
            }
        }
    }

    void click(int x,int y) {
        if (y<TOP) {
            if (y<45) {
                if (x<117) mode=AddV;
                else if (x<220) mode=AddE;
                else if (x<323) mode=SetS;
                else if (x<426) mode=SetT;
                else if (x<516) mode=Delete;
                else if (x<610) mode=Select;
            } else {
                if (x<90) runDijkstra();
                else if (x<173) { if(!states.empty()&&step+1<(int)states.size())++step; }
                else if (x<256) { if(states.empty())runDijkstra(); autoPlay=!states.empty(); }
                else if (x<339) { resetAlgo(); status="Algorithm reset."; }
                else if (x<422) save();
                else if (x<505) load();
            }
            InvalidateRect(hwnd,nullptr,FALSE); return;
        }
        int i=hit(x,y);
        if (mode==AddV) {
            if(vs.size()>=200){status="Maximum 200 vertices.";return;}
            vs.push_back({(int)vs.size(),x,y}); resetAlgo(); status="Added vertex "+std::to_string(vs.back().id);
        } else if (mode==AddE&&i>=0) {
            if (first<0) { first=i; status="First endpoint "+std::to_string(i)+" selected; choose second."; }
            else if (first!=i&&!edgeExists(first,i)) {
                pendingU=first; pendingV=i; first=-1;
                enteringWeight=true; weightText.clear();
                status="Enter a non-negative edge weight.";
            } else { first=-1; status="Invalid or duplicate edge."; }
        } else if (mode==SetS&&i>=0) { source=i; resetAlgo(); status="Start vertex = "+std::to_string(i); }
        else if (mode==SetT&&i>=0) { target=i; resetAlgo(); status="Target vertex = "+std::to_string(i); }
        else if (mode==Delete&&i>=0) {
            es.erase(std::remove_if(es.begin(),es.end(),[&](Edge e){return e.u==i||e.v==i;}),es.end());
            for (auto& e:es) { if(e.u>i)--e.u; if(e.v>i)--e.v; }
            vs.erase(vs.begin()+i);
            for(int k=0;k<(int)vs.size();++k)vs[k].id=k;
            if(source==i)source=-1;else if(source>i)--source;
            if(target==i)target=-1;else if(target>i)--target;
            resetAlgo(); status="Vertex and its edges deleted.";
        } else if (mode==Delete&&i<0) {
            for(int k=0;k<(int)es.size();++k) {
                auto a=vs[es[k].u],b=vs[es[k].v];
                double dx=b.x-a.x,dy=b.y-a.y,len2=dx*dx+dy*dy;
                double t=len2>0?std::clamp(((x-a.x)*dx+(y-a.y)*dy)/len2,0.0,1.0):0.0;
                double qx=a.x+t*dx,qy=a.y+t*dy;
                if(std::hypot(x-qx,y-qy)<10){es.erase(es.begin()+k);resetAlgo();status="Edge deleted.";break;}
            }
        } else if (mode==Select&&i>=0) drag=i;
        InvalidateRect(hwnd,nullptr,FALSE);
    }

    static LRESULT CALLBACK WindowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp);
    static App* self;

public:
    App(){_mkdir("data");load();}

    void run() {
        self=this;
        WNDCLASSA wc={};
        wc.lpfnWndProc=WindowProc; wc.hInstance=GetModuleHandleA(nullptr);
        wc.lpszClassName="DijkstraGDIApp"; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
        RegisterClassA(&wc);
        RECT wr={0,0,W,H};
        AdjustWindowRect(&wr,WS_OVERLAPPEDWINDOW,false);
        hwnd=CreateWindowA("DijkstraGDIApp","Dijkstra Shortest Path Visualizer",
            WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,
            wr.right-wr.left,wr.bottom-wr.top,nullptr,nullptr,wc.hInstance,this);
        SetTimer(hwnd,1,800,nullptr);
        MSG m;
        while(GetMessageA(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageA(&m);}
    }

    LRESULT proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
        hwnd=h;
        if(msg==WM_PAINT) {
            PAINTSTRUCT ps; HDC real=BeginPaint(h,&ps);
            HDC dc=CreateCompatibleDC(real);
            HBITMAP bmp=CreateCompatibleBitmap(real,W,H);
            HGDIOBJ old=SelectObject(dc,bmp);
            draw(dc);
            BitBlt(real,0,0,W,H,dc,0,0,SRCCOPY);
            SelectObject(dc,old); DeleteObject(bmp); DeleteDC(dc);
            EndPaint(h,&ps); return 0;
        }
        if(msg==WM_LBUTTONDOWN) {
            int x=LOWORD(lp),y=HIWORD(lp);
            click(x,y); return 0;
        }
        if(msg==WM_MOUSEMOVE&&drag>=0&&mode==Select&&(wp&MK_LBUTTON)) {
            int x=LOWORD(lp),y=HIWORD(lp);
            vs[drag].x=std::clamp(x,R+5,W-R-5);
            vs[drag].y=std::clamp(y,TOP+R,H-65);
            InvalidateRect(h,nullptr,false); return 0;
        }
        if(msg==WM_LBUTTONUP){drag=-1;return 0;}
        if(msg==WM_CHAR) {
            char ch=(char)wp;
            if(enteringWeight) {
                if(ch=='\r') {
                    try {
                        size_t used=0; double w=std::stod(weightText,&used);
                        if(used==weightText.size()&&w>=0&&std::isfinite(w)) {
                            es.push_back({pendingU,pendingV,w}); enteringWeight=false;
                            resetAlgo(); status="Edge added.";
                        } else status="Enter a valid non-negative number.";
                    } catch(...) { status="Enter a valid non-negative number."; }
                } else if(ch=='\b') {
                    if(!weightText.empty())weightText.pop_back();
                } else if((ch>='0'&&ch<='9')||ch=='.') {
                    if(ch!='.'||weightText.find('.')==std::string::npos)weightText+=ch;
                }
            } else if(ch==' ') {
                if(states.empty())runDijkstra();
                autoPlay=!states.empty();
            }
            InvalidateRect(h,nullptr,false); return 0;
        }
        if(msg==WM_KEYDOWN) {
            if(wp==VK_ESCAPE) {
                if(enteringWeight){enteringWeight=false;status="Edge creation cancelled.";InvalidateRect(h,nullptr,false);}
                else PostQuitMessage(0);
            } else if(wp==VK_LEFT&&!states.empty()&&step>0) {--step;InvalidateRect(h,nullptr,false);}
            else if(wp==VK_RIGHT&&!states.empty()&&step+1<(int)states.size()) {++step;InvalidateRect(h,nullptr,false);}
            return 0;
        }
        if(msg==WM_TIMER&&wp==1&&autoPlay&&!states.empty()) {
            if(step+1<(int)states.size())++step; else autoPlay=false;
            InvalidateRect(h,nullptr,false); return 0;
        }
        if(msg==WM_DESTROY){KillTimer(h,1);PostQuitMessage(0);return 0;}
        return DefWindowProcA(h,msg,wp,lp);
    }
};

App* App::self=nullptr;

LRESULT CALLBACK App::WindowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    return self?self->proc(h,msg,wp,lp):DefWindowProcA(h,msg,wp,lp);
}

int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int) {
    App app;
    app.run();
    return 0;
}
