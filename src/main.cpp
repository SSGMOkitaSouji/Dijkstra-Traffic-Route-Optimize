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
    std::vector<std::pair<double,int>> heap;
    int current = -1;
    std::string message;
};

struct MinHeap : std::priority_queue<std::pair<double,int>,
                                     std::vector<std::pair<double,int>>,
                                     std::greater<std::pair<double,int>>> {
    const std::vector<std::pair<double,int>>& values() const { return this->c; }
};

class App {
    static const int W = 1440, H = 900, TOP = 118, BOTTOM = 48, SIDEBAR = 390, R = 24;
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
    static const COLORREF PANEL2 = RGB(29,36,49);
    static const COLORREF BORDER = RGB(58,69,87);
    static const COLORREF CYAN = RGB(65,190,220);
    static const COLORREF GREEN = RGB(70,205,130);
    static const COLORREF ORANGE = RGB(245,170,65);
    static const COLORREF RED = RGB(235,90,90);
    static const COLORREF WHITE = RGB(245,245,245);
    static const COLORREF GREY = RGB(115,130,150);
    static const COLORREF BLUE = RGB(65,83,110);
    static const COLORREF PURPLE = RGB(120,100,170);

    void text(HDC dc, const std::string& s, int x, int y, COLORREF c = WHITE,
              int size = 14, bool bold = false) {
        HFONT font=CreateFontA(-size,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,
                               DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,"Segoe UI");
        HGDIOBJ old=SelectObject(dc,font);
        SetTextColor(dc, c);
        SetBkMode(dc, TRANSPARENT);
        TextOutA(dc, x, y, s.c_str(), (int)s.size());
        SelectObject(dc,old);
        DeleteObject(font);
    }

    void button(HDC dc, int x, int y, int w, int h, const char* label,
                bool active = false, bool primary = false) {
        COLORREF fill=primary?RGB(50,115,185):(active?RGB(42,105,126):RGB(47,57,73));
        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, 1, primary?RGB(82,153,225):(active?CYAN:BORDER));
        HGDIOBJ oldBrush = SelectObject(dc, brush);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        RoundRect(dc,x,y,x+w,y+h,8,8);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
        std::string caption(label);
        SIZE sz={};
        GetTextExtentPoint32A(dc,caption.c_str(),(int)caption.size(),&sz);
        text(dc,caption,x+(w-sz.cx)/2,y+(h-16)/2,WHITE,14,true);
    }

    void roundPanel(HDC dc, const RECT& rect, COLORREF fill, COLORREF border) {
        HBRUSH brush=CreateSolidBrush(fill);
        HPEN pen=CreatePen(PS_SOLID,1,border);
        HGDIOBJ oldBrush=SelectObject(dc,brush);
        HGDIOBJ oldPen=SelectObject(dc,pen);
        RoundRect(dc,rect.left,rect.top,rect.right,rect.bottom,12,12);
        SelectObject(dc,oldBrush); SelectObject(dc,oldPen);
        DeleteObject(brush); DeleteObject(pen);
    }

    int paragraph(HDC dc, const std::string& value, RECT rect, COLORREF color,
                  int size = 12, bool bold = false) {
        HFONT font=CreateFontA(-size,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,
                               DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,"Segoe UI");
        HGDIOBJ old=SelectObject(dc,font);
        SetTextColor(dc,color); SetBkMode(dc,TRANSPARENT);
        RECT measured=rect;
        DrawTextA(dc,value.c_str(),(int)value.size(),&measured,DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
        int height=std::max(size+2,(int)(measured.bottom-measured.top));
        rect.bottom=rect.top+height;
        DrawTextA(dc,value.c_str(),(int)value.size(),&rect,DT_WORDBREAK|DT_NOPREFIX);
        SelectObject(dc,old); DeleteObject(font);
        return height;
    }

    static std::string distanceText(double value) {
        if(std::isinf(value))return "INF";
        std::ostringstream out;
        out<<std::setprecision(5)<<value;
        return out.str();
    }

    static std::string nodeName(int id) {
        if(id<26)return std::string(1,(char)('A'+id));
        return std::string(1,(char)('A'+id%26))+std::to_string(id/26);
    }

    int clientWidth() const {
        RECT r={}; GetClientRect(hwnd,&r); return r.right;
    }

    int clientHeight() const {
        RECT r={}; GetClientRect(hwnd,&r); return r.bottom;
    }

    int mapRight() const {
        return std::max(640,clientWidth()-SIDEBAR);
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
        if(states.empty()||step!=(int)states.size()-1)return false;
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
        s.d[source]=0; s.message="Initialize: distance("+nodeName(source)+")=0; all others=INF.";
        MinHeap q;
        q.push({0,source});
        auto captureHeap=[&]() {
            return q.values();
        };
        s.heap=captureHeap();
        states.push_back(s);
        while (!q.empty()) {
            auto [du,u]=q.top(); q.pop();
            if (s.done[u]||du>s.d[u]) continue;
            s.done[u]=true; s.current=u;
            s.heap=captureHeap();
            s.message="Visit "+nodeName(u)+".";
            states.push_back(s);
            for (auto [v,w]:adj[u]) {
                if (!s.done[v]&&s.d[u]+w<s.d[v]) {
                    s.d[v]=s.d[u]+w; s.parent[v]=u; q.push({s.d[v],v});
                    s.current=u;
                    s.heap=captureHeap();
                    s.message="Relax "+nodeName(u)+" -> "+nodeName(v)+
                               "; distance("+nodeName(v)+") = "+distanceText(s.d[v])+".";
                    states.push_back(s);
                }
            }
        }
        s.current=-1;
        s.heap.clear();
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
            if (!(f>>x>>y)||x<R||x>W-SIDEBAR-R||y<TOP+R||y>H-BOTTOM-R) {
                status="Invalid vertex data."; return;
            }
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
        int width=clientWidth(),height=clientHeight(),right=mapRight();
        int canvasBottom=std::max(TOP+100,height-BOTTOM);
        HBRUSH bg=CreateSolidBrush(BG);
        RECT full={0,0,width,height}; FillRect(dc,&full,bg); DeleteObject(bg);

        int saved=SaveDC(dc);
        IntersectClipRect(dc,0,TOP,right,canvasBottom);
        HPEN grid=CreatePen(PS_SOLID,1,RGB(31,39,52));
        HGDIOBJ oldPen=SelectObject(dc,grid);
        for(int x=24;x<right;x+=48){MoveToEx(dc,x,TOP,nullptr);LineTo(dc,x,canvasBottom);}
        for(int y=TOP+24;y<canvasBottom;y+=48){MoveToEx(dc,0,y,nullptr);LineTo(dc,right,y);}
        SelectObject(dc,oldPen);DeleteObject(grid);

        for (const auto& e:es) {
            int ax=vs[e.u].x,ay=vs[e.u].y,bx=vs[e.v].x,by=vs[e.v].y;
            double dx=bx-ax,dy=by-ay,len=std::hypot(dx,dy); if(len<1)continue;
            double ux=dx/len,uy=dy/len;
            bool highlight=onPath(e.u,e.v);
            HPEN shadow=CreatePen(PS_SOLID,highlight?8:5,RGB(17,23,33));
            HGDIOBJ prev=SelectObject(dc,shadow);
            MoveToEx(dc,(int)(ax+ux*R),(int)(ay+uy*R),nullptr);
            LineTo(dc,(int)(bx-ux*R),(int)(by-uy*R));
            SelectObject(dc,prev);DeleteObject(shadow);
            HPEN road=CreatePen(PS_SOLID,highlight?4:2,highlight?GREEN:RGB(83,101,125));
            prev=SelectObject(dc,road);
            MoveToEx(dc,(int)(ax+ux*R),(int)(ay+uy*R),nullptr);
            LineTo(dc,(int)(bx-ux*R),(int)(by-uy*R));
            SelectObject(dc,prev);DeleteObject(road);

            int mx=(ax+bx)/2,my=(ay+by)/2;
            RECT tag={mx-24,my-14,mx+24,my+14};
            roundPanel(dc,tag,PANEL2,BORDER);
            text(dc,distanceText(e.w),mx-18,my-9,WHITE,13,true);
        }

        const State* cur=states.empty()?nullptr:&states[step];
        bool finished=cur&&step==(int)states.size()-1;
        for (int i=0;i<(int)vs.size();++i) {
            int x=vs[i].x,y=vs[i].y;
            bool isCurrent=cur&&cur->current==i&&!finished;
            if(i==source||i==target) {
                HPEN ring=CreatePen(PS_DOT,2,i==source?GREEN:ORANGE);
                HGDIOBJ prev=SelectObject(dc,ring);
                HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
                Ellipse(dc,x-R-7,y-R-7,x+R+7,y+R+7);
                SelectObject(dc,oldBrush);SelectObject(dc,prev);DeleteObject(ring);
            }
            COLORREF color=i==source?GREEN:(i==target?ORANGE:
                (isCurrent?CYAN:(cur&&cur->done[i]?RGB(61,87,113):BLUE)));
            HBRUSH brush=CreateSolidBrush(color);
            HPEN pen=CreatePen(PS_SOLID,2,i==source?RGB(143,247,190):RGB(100,145,194));
            HGDIOBJ oldBrush=SelectObject(dc,brush),prev=SelectObject(dc,pen);
            Ellipse(dc,x-R,y-R,x+R,y+R);
            SelectObject(dc,oldBrush);SelectObject(dc,prev);DeleteObject(brush);DeleteObject(pen);
            text(dc,nodeName(i),x-8,y-15,WHITE,16,true);
            std::string dist=cur?distanceText(cur->d[i]):(i==source?"0":"INF");
            SIZE extent={}; GetTextExtentPoint32A(dc,dist.c_str(),(int)dist.size(),&extent);
            text(dc,dist,x-extent.cx/2,y+5,WHITE,11);
        }
        RestoreDC(dc,saved);

        HBRUSH top=CreateSolidBrush(PANEL2);
        RECT topRect={0,0,width,TOP};FillRect(dc,&topRect,top);DeleteObject(top);
        HPEN divider=CreatePen(PS_SOLID,1,BORDER);
        oldPen=SelectObject(dc,divider);MoveToEx(dc,0,TOP-1,nullptr);LineTo(dc,width,TOP-1);
        SelectObject(dc,oldPen);DeleteObject(divider);
        text(dc,"ROUTE",24,16,CYAN,12,true);
        text(dc,"TRAFFIC LAB",24,34,WHITE,20,true);
        text(dc,"Shortest path  /  Dijkstra",24,67,GREY,12);
        text(dc,status,24,91,enteringWeight?ORANGE:GREY,12);

        button(dc,278,15,104,38,"Add place",mode==AddV);
        button(dc,390,15,94,38,"Add road",mode==AddE);
        button(dc,492,15,92,38,"Set start",mode==SetS);
        button(dc,592,15,112,38,"Set target",mode==SetT);
        button(dc,712,15,82,38,"Delete",mode==Delete);
        button(dc,802,15,82,38,"Select",mode==Select);
        button(dc,278,66,76,38,"Run",false,true);
        button(dc,362,66,76,38,"Step");
        button(dc,446,66,82,38,autoPlay?"Pause":"Auto",autoPlay);
        button(dc,536,66,82,38,"Reset");
        button(dc,626,66,76,38,"Save");
        button(dc,710,66,76,38,"Load");
        text(dc,std::to_string(vs.size())+" places  |  "+std::to_string(es.size())+" roads",
             806,77,CYAN,13,true);
        if(enteringWeight)text(dc,"Weight: "+weightText+" (Enter)",806,96,ORANGE,11);

        HBRUSH sidebar=CreateSolidBrush(PANEL2);
        RECT sideRect={right,TOP,width,height};FillRect(dc,&sideRect,sidebar);DeleteObject(sidebar);
        divider=CreatePen(PS_SOLID,1,BORDER);
        oldPen=SelectObject(dc,divider);MoveToEx(dc,right,TOP,nullptr);LineTo(dc,right,height);
        SelectObject(dc,oldPen);DeleteObject(divider);
        int sx=right+18,panelWidth=width-right-36;
        text(dc,"ALGORITHM",sx,TOP+14,CYAN,11,true);
        text(dc,"Dijkstra inspector",sx,TOP+34,WHITE,18,true);
        text(dc,"Min-priority queue  /  O((V+E) log V)",sx,TOP+59,GREY,11);
        if(cur)
            text(dc,"STEP "+std::to_string(step+1)+" / "+std::to_string(states.size()),
                 sx+panelWidth-100,TOP+18,ORANGE,11,true);

        int tableY=TOP+91;
        text(dc,"DISTANCE TABLE",sx,tableY,CYAN,11,true);
        text(dc,"PLACE",sx,tableY+24,GREY,10,true);
        text(dc,"DIST",sx+94,tableY+24,GREY,10,true);
        text(dc,"PREV",sx+190,tableY+24,GREY,10,true);
        text(dc,"STATUS",sx+257,tableY+24,GREY,10,true);
        int rowY=tableY+44;
        int shown=std::min((int)vs.size(),7);
        for(int i=0;i<shown;++i) {
            int y=rowY+i*22;
            if(i%2==0) {
                HBRUSH row=CreateSolidBrush(RGB(32,40,54));
                RECT rr={sx-5,y-3,sx+panelWidth+5,y+18};FillRect(dc,&rr,row);DeleteObject(row);
            }
            bool current=cur&&cur->current==i&&!finished;
            bool visited=cur&&cur->done[i];
            bool queued=cur&&!std::isinf(cur->d[i])&&!visited;
            COLORREF tone=current?ORANGE:(visited?GREEN:(queued?CYAN:WHITE));
            std::string dist=cur?distanceText(cur->d[i]):(i==source?"0":"INF");
            std::string prev=cur&&cur->parent[i]>=0?nodeName(cur->parent[i]):"-";
            std::string state=current?"CURRENT":(visited?"VISITED":(queued?"IN QUEUE":"UNSEEN"));
            text(dc,nodeName(i),sx,y,tone,12,true);
            text(dc,dist,sx+94,y,tone,12);
            text(dc,prev,sx+190,y,WHITE,12);
            text(dc,state,sx+257,y,tone,10);
        }
        if((int)vs.size()>shown)
            text(dc,"+ "+std::to_string(vs.size()-shown)+" more places",sx,rowY+shown*22,GREY,11);
        int heapY=TOP+292;
        HPEN line=CreatePen(PS_SOLID,1,BORDER);
        oldPen=SelectObject(dc,line);MoveToEx(dc,sx,heapY-15,nullptr);LineTo(dc,width-18,heapY-15);
        SelectObject(dc,oldPen);DeleteObject(line);
        text(dc,"MIN HEAP",sx,heapY,CYAN,11,true);
        text(dc,cur?"top first":"ready to run",sx+panelWidth-95,heapY,GREY,10);
        int heapBase=heapY+31;
        std::vector<std::pair<double,int>> heapItems=cur?cur->heap:std::vector<std::pair<double,int>>();
        int heapCount=std::min((int)heapItems.size(),7);
        if(heapCount==0) {
            text(dc,cur?"Queue is empty":"Set start and target, then run",sx+8,heapBase+14,GREY,12);
        } else {
            int cx=sx+panelWidth/2;
            int positionsX[7]={cx,cx-82,cx+82,cx-126,cx-42,cx+42,cx+126};
            int positionsY[7]={heapBase+5,heapBase+40,heapBase+40,heapBase+75,heapBase+75,heapBase+75,heapBase+75};
            HPEN branch=CreatePen(PS_SOLID,1,BORDER);
            oldPen=SelectObject(dc,branch);
            for(int i=1;i<heapCount;++i) {
                int parent=(i-1)/2;
                MoveToEx(dc,positionsX[parent],positionsY[parent]+13,nullptr);
                LineTo(dc,positionsX[i],positionsY[i]+13);
            }
            SelectObject(dc,oldPen);DeleteObject(branch);
            for(int i=0;i<heapCount;++i) {
                int x=positionsX[i],y=positionsY[i];
                RECT bubble={x-35,y-13,x+35,y+15};
                roundPanel(dc,bubble,i==0?RGB(52,85,120):PANEL,BORDER);
                text(dc,nodeName(heapItems[i].second)+" "+distanceText(heapItems[i].first),
                     x-28,y-7,i==0?WHITE:GREY,10,true);
            }
        }
        if((int)heapItems.size()>heapCount)
            text(dc,"+"+std::to_string(heapItems.size()-heapCount)+" items",width-100,heapBase+76,GREY,10);

        int logY=TOP+414;
        line=CreatePen(PS_SOLID,1,BORDER);
        oldPen=SelectObject(dc,line);MoveToEx(dc,sx,logY-15,nullptr);LineTo(dc,width-18,logY-15);
        SelectObject(dc,oldPen);DeleteObject(line);
        text(dc,"ALGORITHM LOG",sx,logY,CYAN,11,true);
        int summaryY=height-112;
        int logTop=logY+25;
        if(states.empty()) {
            RECT hint={sx,logTop,sx+panelWidth,summaryY-12};
            paragraph(dc,"Run the algorithm to see initialization, visited places, road relaxations, and how the queue changes at every step.",
                      hint,GREY,12);
        } else {
            int firstLog=std::max(0,step-7);
            int y=logTop;
            for(int i=firstLog;i<=step&&y<summaryY-18;++i) {
                COLORREF accent=i==step?ORANGE:(i==0?GREEN:CYAN);
                text(dc,"STEP "+std::to_string(i+1),sx,y,accent,10,true);
                RECT message={sx,y+15,sx+panelWidth,summaryY-8};
                int used=paragraph(dc,states[i].message,message,WHITE,12);
                y+=15+used+8;
            }
        }

        RECT summary={right+12,summaryY,width-12,height-12};
        roundPanel(dc,summary,RGB(35,51,63),RGB(55,102,112));
        if(finished&&!path().empty()) {
            std::vector<int> route=path();
            std::ostringstream out;out<<"OPTIMAL ROUTE  ";
            for(size_t i=0;i<route.size();++i){if(i)out<<" > ";out<<nodeName(route[i]);}
            text(dc,out.str(),summary.left+12,summary.top+10,CYAN,11,true);
            text(dc,"TOTAL COST   "+distanceText(cur->d[target]),summary.left+12,summary.top+34,GREEN,15,true);
        } else if(finished) {
            text(dc,"NO ROUTE FOUND",summary.left+12,summary.top+12,ORANGE,13,true);
            text(dc,"The destination is unreachable.",summary.left+12,summary.top+37,WHITE,11);
        } else {
            text(dc,"OPTIMAL ROUTE",summary.left+12,summary.top+10,GREY,11,true);
            text(dc,"Run the algorithm to calculate the route.",summary.left+12,summary.top+34,WHITE,11);
        }

        RECT mapInfo={18,canvasBottom-60,right-18,canvasBottom-14};
        roundPanel(dc,mapInfo,RGB(31,40,54),BORDER);
        if(finished&& !path().empty()) {
            std::ostringstream info;info<<"SHORTEST ROUTE: ";
            auto route=path();
            for(size_t i=0;i<route.size();++i){if(i)info<<"  >  ";info<<nodeName(route[i]);}
            info<<"     TOTAL "<<distanceText(cur->d[target]);
            text(dc,info.str(),mapInfo.left+14,mapInfo.top+14,GREEN,13,true);
        } else {
            text(dc,"MAP SIMULATION",mapInfo.left+14,mapInfo.top+7,CYAN,10,true);
            text(dc,"Create places and roads, then run Dijkstra to find the lowest-cost route.",
                 mapInfo.left+14,mapInfo.top+23,WHITE,12);
        }
    }

    void click(int x,int y) {
        if (y<TOP) {
            if (y<58) {
                if (x>=278&&x<382) mode=AddV;
                else if (x>=390&&x<484) mode=AddE;
                else if (x>=492&&x<584) mode=SetS;
                else if (x>=592&&x<704) mode=SetT;
                else if (x>=712&&x<794) mode=Delete;
                else if (x>=802&&x<884) mode=Select;
            } else {
                if (x>=278&&x<354) runDijkstra();
                else if (x>=362&&x<438) { if(!states.empty()&&step+1<(int)states.size())++step; }
                else if (x>=446&&x<528) { if(states.empty())runDijkstra(); autoPlay=!states.empty(); }
                else if (x>=536&&x<618) { resetAlgo(); status="Algorithm reset."; }
                else if (x>=626&&x<702) save();
                else if (x>=710&&x<786) load();
            }
            InvalidateRect(hwnd,nullptr,FALSE); return;
        }
        int i=(x<mapRight()&&y<clientHeight()-BOTTOM)?hit(x,y):-1;
        if (mode==AddV) {
            if(x<mapRight()&&y<clientHeight()-BOTTOM) {
                if(vs.size()>=200)status="Maximum 200 places.";
                else {
                    int px=std::clamp(x,R+6,mapRight()-R-10);
                    int py=std::clamp(y,TOP+R+6,clientHeight()-BOTTOM-R-8);
                    vs.push_back({(int)vs.size(),px,py});resetAlgo();
                    status="Added place "+nodeName(vs.back().id)+".";
                }
            }
        } else if (mode==AddE&&i>=0) {
            if (first<0) { first=i; status="First place "+nodeName(i)+" selected; choose the next place."; }
            else if (first!=i&&!edgeExists(first,i)) {
                pendingU=first; pendingV=i; first=-1;
                enteringWeight=true; weightText.clear();
                status="Enter non-negative road cost, then press Enter.";
                SetFocus(hwnd);
            } else { first=-1; status="Invalid or duplicate edge."; }
        } else if (mode==SetS&&i>=0) { source=i; resetAlgo(); status="Start place = "+nodeName(i)+"."; }
        else if (mode==SetT&&i>=0) { target=i; resetAlgo(); status="Destination = "+nodeName(i)+"."; }
        else if (mode==Delete&&i>=0) {
            es.erase(std::remove_if(es.begin(),es.end(),[&](Edge e){return e.u==i||e.v==i;}),es.end());
            for (auto& e:es) { if(e.u>i)--e.u; if(e.v>i)--e.v; }
            vs.erase(vs.begin()+i);
            for(int k=0;k<(int)vs.size();++k)vs[k].id=k;
            if(source==i)source=-1;else if(source>i)--source;
            if(target==i)target=-1;else if(target>i)--target;
            resetAlgo(); status="Place and connected roads deleted.";
        } else if (mode==Delete&&i<0) {
            for(int k=0;k<(int)es.size();++k) {
                auto a=vs[es[k].u],b=vs[es[k].v];
                double dx=b.x-a.x,dy=b.y-a.y,len2=dx*dx+dy*dy;
                double t=len2>0?std::clamp(((x-a.x)*dx+(y-a.y)*dy)/len2,0.0,1.0):0.0;
                double qx=a.x+t*dx,qy=a.y+t*dy;
                if(x<mapRight()&&y<clientHeight()-BOTTOM&&std::hypot(x-qx,y-qy)<10){
                    es.erase(es.begin()+k);resetAlgo();status="Road deleted.";break;
                }
            }
        } else if (mode==Select&&i>=0) drag=i;
        InvalidateRect(hwnd,nullptr,FALSE);
    }

    static LRESULT CALLBACK WindowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp);
    static App* self;

public:
    App() {
        char executable[MAX_PATH]={};
        DWORD length=GetModuleFileNameA(nullptr,executable,MAX_PATH);
        if(length==0||length>=MAX_PATH) {
            status="Cannot locate the application folder.";
            return;
        }
        std::string path(executable,length);
        size_t separator=path.find_last_of("\\/");
        if(separator==std::string::npos||!SetCurrentDirectoryA(path.substr(0,separator).c_str())) {
            status="Cannot open the application folder.";
            return;
        }
        _mkdir("data");
        load();
    }

    void run() {
        self=this;
        WNDCLASSA wc={};
        wc.lpfnWndProc=WindowProc; wc.hInstance=GetModuleHandleA(nullptr);
        wc.lpszClassName="DijkstraGDIApp"; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
        wc.style=CS_HREDRAW|CS_VREDRAW;
        RegisterClassA(&wc);
        RECT wr={0,0,W,H};
        AdjustWindowRect(&wr,WS_OVERLAPPEDWINDOW,false);
        hwnd=CreateWindowA("DijkstraGDIApp","Traffic Route Lab - Dijkstra Visualizer",
            WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,
            wr.right-wr.left,wr.bottom-wr.top,nullptr,nullptr,wc.hInstance,this);
        SetTimer(hwnd,1,800,nullptr);
        MSG m;
        while(GetMessageA(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageA(&m);}
    }

    LRESULT proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
        hwnd=h;
        if(msg==WM_GETMINMAXINFO) {
            MINMAXINFO* limits=(MINMAXINFO*)lp;
            RECT minimum={0,0,1100,680};
            AdjustWindowRect(&minimum,WS_OVERLAPPEDWINDOW,FALSE);
            limits->ptMinTrackSize.x=minimum.right-minimum.left;
            limits->ptMinTrackSize.y=minimum.bottom-minimum.top;
            return 0;
        }
        if(msg==WM_PAINT) {
            PAINTSTRUCT ps; HDC real=BeginPaint(h,&ps);
            RECT bounds={};GetClientRect(h,&bounds);
            int width=bounds.right,height=bounds.bottom;
            HDC dc=CreateCompatibleDC(real);
            HBITMAP bmp=CreateCompatibleBitmap(real,width,height);
            HGDIOBJ old=SelectObject(dc,bmp);
            draw(dc);
            BitBlt(real,0,0,width,height,dc,0,0,SRCCOPY);
            SelectObject(dc,old); DeleteObject(bmp); DeleteDC(dc);
            EndPaint(h,&ps); return 0;
        }
        if(msg==WM_LBUTTONDOWN) {
            int x=LOWORD(lp),y=HIWORD(lp);
            click(x,y); return 0;
        }
        if(msg==WM_MOUSEMOVE&&drag>=0&&mode==Select&&(wp&MK_LBUTTON)) {
            int x=LOWORD(lp),y=HIWORD(lp);
            vs[drag].x=std::clamp(x,R+6,mapRight()-R-10);
            vs[drag].y=std::clamp(y,TOP+R+6,clientHeight()-BOTTOM-R-8);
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
