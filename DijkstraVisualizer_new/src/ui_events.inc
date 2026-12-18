    // ================================================================= events
    int placeAt(double x,double y) const {
        for(int i=(int)vs.size()-1;i>=0;--i) {
            gp::PointF p=project(vs[i].lat,vs[i].lon);
            if(std::hypot(x-p.X,y-p.Y)<=21)return i;
        }
        return -1;
    }
    void updateLayout() {
        RECT r={}; GetClientRect(hwnd,&r);
        if(r.right<=0||r.bottom<=0)return;
        scale=std::min(r.right/(double)DESIGN_W,r.bottom/(double)DESIGN_H);
        W=r.right/scale; H=r.bottom/scale;
    }
    void mouseDown(double x,double y) {
        if(askingWeight)return;
        // hot areas drawn later are on top
        for(int i=(int)hots.size()-1;i>=0;--i)
            if(hots[i].area.Contains((gp::REAL)x,(gp::REAL)y)) {
                auto action=hots[i].action;   // copy: the action may trigger a repaint
                status.clear(); action(); refresh(); return;
            }
        if(!mapRect().Contains((gp::REAL)x,(gp::REAL)y)||y>mapRect().GetBottom()-119)return;
        pressed=true; moved=false; pressX=x; pressY=y;
        dragNode=placeAt(x,y);
        pressCX=worldX(centerLon,zoom); pressCY=worldY(centerLat,zoom);
        SetCapture(hwnd);
    }
    void mouseMove(double x,double y) {
        if(!pressed)return;
        if(!moved&&std::hypot(x-pressX,y-pressY)<5)return;
        moved=true;
        if(dragNode>=0) {
            unproject(x,y,vs[dragNode].lat,vs[dragNode].lon);
            makeCustom();
        } else {
            centerLon=lonAt(pressCX-(x-pressX),zoom);
            centerLat=latAt(pressCY-(y-pressY),zoom);
        }
        refresh();
    }
    void mouseUp(double x,double y) {
        if(!pressed)return;
        pressed=false; ReleaseCapture();
        if(!moved) {
            status.clear();
            if(dragNode>=0)placeClicked(dragNode);
            else if(mode==AddV)addPlace(x,y);
        }
        dragNode=-1; refresh();
    }
    void rightClick(double x,double y) {
        if(askingWeight||!mapRect().Contains((gp::REAL)x,(gp::REAL)y))return;
        int i=placeAt(x,y);
        if(i>=0) {
            int k=popup({"Set as start","Set as target","-","Delete place"},(float)x,(float)y);
            if(k==0) { source=i; runDijkstra(); }
            else if(k==1) { target=i; runDijkstra(); }
            else if(k==3)removePlace(i);
        } else for(int e=0;e<(int)es.size();++e) {
            std::vector<gp::PointF> shape=edgeShape(es[e]);
            for(size_t s=1;s<shape.size();++s) {
                double ax=shape[s-1].X,ay=shape[s-1].Y,dx=shape[s].X-ax,dy=shape[s].Y-ay,len=dx*dx+dy*dy;
                double t=len>0?std::max(0.0,std::min(1.0,((x-ax)*dx+(y-ay)*dy)/len)):0;
                if(std::hypot(x-ax-t*dx,y-ay-t*dy)<8) {
                    int k=popup({"Traffic: low","Traffic: medium","Traffic: high","-","Delete road"},
                                (float)x,(float)y,es[e].traffic);
                    if(k>=0&&k<3) { es[e].traffic=k; runDijkstra(); }
                    else if(k==4) { es.erase(es.begin()+e); makeCustom(); resetAlgo(); status="Road deleted."; }
                    refresh(); return;
                }
            }
        }
        refresh();
    }
    void wheel(double x,double y,int delta) {
        int direction=delta>0?1:-1;
        if(mapRect().Contains((gp::REAL)x,(gp::REAL)y))zoomBy(0.25*direction,x,y);
        else if(x>W-338&&y>231&&y<600) { tableScroll-=direction; refresh(); }
        else if(x<336&&y>535) {
            int rows=std::max(1,(int)((H-27-90-572)/40));
            int maxStart=std::max(0,(int)visitStates().size()-rows);
            if(stepScroll<0)stepScroll=maxStart;
            stepScroll=std::max(0,std::min(maxStart,stepScroll-direction));
            refresh();
        }
    }
    void paint() {
        PAINTSTRUCT ps; HDC real=BeginPaint(hwnd,&ps);
        RECT r={}; GetClientRect(hwnd,&r);
        if(r.right>0&&r.bottom>0) {
            updateLayout();
            HDC dc=CreateCompatibleDC(real);
            HBITMAP bitmap=CreateCompatibleBitmap(real,r.right,r.bottom);
            HGDIOBJ old=SelectObject(dc,bitmap);
            {
                gp::Graphics graphics(dc);
                graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
                graphics.SetTextRenderingHint(gp::TextRenderingHintAntiAlias);
                graphics.SetInterpolationMode(gp::InterpolationModeHighQualityBilinear);
                graphics.ScaleTransform((gp::REAL)scale,(gp::REAL)scale);
                g=&graphics; draw(); g=nullptr;
            }
            BitBlt(real,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
            SelectObject(dc,old); DeleteObject(bitmap); DeleteDC(dc);
        }
        EndPaint(hwnd,&ps);
    }

    static LRESULT CALLBACK WindowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp);
    static App* self;

    LRESULT proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
        hwnd=h;
        double x=(short)LOWORD(lp)/scale,y=(short)HIWORD(lp)/scale;
        switch(msg) {
        case WM_GETMINMAXINFO: {
            MINMAXINFO* limits=(MINMAXINFO*)lp;
            limits->ptMinTrackSize.x=1100; limits->ptMinTrackSize.y=660;
            return 0;
        }
        case WM_PAINT: paint(); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_SIZE: updateLayout(); refresh(); return 0;
        case WM_NETDATA: receiveData(); return 0;
        case WM_LBUTTONDOWN: mouseDown(x,y); return 0;
        case WM_MOUSEMOVE: mouseMove(x,y); return 0;
        case WM_LBUTTONUP: mouseUp(x,y); return 0;
        case WM_CAPTURECHANGED: pressed=false; return 0;
        case WM_RBUTTONUP: rightClick(x,y); return 0;
        case WM_MOUSEWHEEL: {
            POINT p={(short)LOWORD(lp),(short)HIWORD(lp)};
            ScreenToClient(h,&p);
            wheel(p.x/scale,p.y/scale,GET_WHEEL_DELTA_WPARAM(wp));
            return 0;
        }
        case WM_CHAR: {
            char ch=(char)wp;
            if(askingWeight) {
                if(ch=='\r')confirmWeight();
                else if(ch=='\b') { if(!weightText.empty())weightText.pop_back(); }
                else if(((ch>='0'&&ch<='9')||(ch=='.'&&weightText.find('.')==std::string::npos))&&
                        weightText.size()<10)weightText+=ch;
            } else if(ch==' ')toggleAuto();
            refresh(); return 0;
        }
        case WM_KEYDOWN: {
            bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
            if(wp==VK_ESCAPE) {
                if(askingWeight)askingWeight=false;
                else if(mode!=Select) { mode=Select; first=-1; status.clear(); }
                else DestroyWindow(h);
            } else if(ctrl&&wp=='S')save();
            else if(ctrl&&wp=='O')importGraph();
            else if(wp==VK_LEFT&&step>0) { --step; autoPlay=false; stepScroll=-1; }
            else if(wp==VK_RIGHT&&step+1<(int)states.size()) { ++step; stepScroll=-1; }
            refresh(); return 0;
        }
        case WM_TIMER:
            if(wp==1&&autoPlay) {
                if(step+1<(int)states.size())++step;
                if(finished())autoPlay=false;
                refresh();
            } else if(wp==2)refresh();   // clock
            return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(h,msg,wp,lp);
    }

public:
    void run() {
        char executable[MAX_PATH]={};
        DWORD length=GetModuleFileNameA(nullptr,executable,MAX_PATH);
        if(length>0&&length<MAX_PATH) {
            std::string folder(executable,length);
            SetCurrentDirectoryA(folder.substr(0,folder.find_last_of("\\/")).c_str());
        }
        _mkdir("data"); _mkdir("data\\tiles"); _mkdir("data\\routes");

        self=this;
        WNDCLASSW wc={};
        wc.lpfnWndProc=WindowProc; wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpszClassName=L"DijkstraGDIApp";
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        RegisterClassW(&wc);
        hwnd=CreateWindowW(L"DijkstraGDIApp",L"Traffic Route Lab - Dijkstra Visualizer",
            WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1440,900,nullptr,nullptr,wc.hInstance,nullptr);
        if(!hwnd)return;
        net.start(hwnd);
        ShowWindow(hwnd,SW_MAXIMIZE);
        updateLayout();
        loadMap(0);
        SetTimer(hwnd,1,delay,nullptr);
        SetTimer(hwnd,2,15000,nullptr);
        MSG m;
        while(GetMessageW(&m,nullptr,0,0)>0) { TranslateMessage(&m); DispatchMessageW(&m); }
        net.stop();
        tiles.clear();
    }
