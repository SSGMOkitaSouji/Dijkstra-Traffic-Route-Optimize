    // ================================================================ drawing
    void drawBanner() {
        float w=(float)W;
        box(-10,-10,w+20,88,rgb(th().header),rgb(th().border),0);
        circle(59,38,22,rgb(0x0F2E55),rgb(BLUE),2);
        {
            gp::Pen road(rgb(CYAN),7); road.SetStartCap(gp::LineCapRound); road.SetEndCap(gp::LineCapRound);
            g->DrawBezier(&road,50.0f,55.0f,82.0f,40.0f,38.0f,34.0f,68.0f,21.0f);
            line(58,44,61,40,rgb(0xFFFFFF),1.5f); line(57,33,61,28,rgb(0xFFFFFF),1.5f);
        }
        text("Dijkstra Traffic Route Optimize",95,13,24,ink(),true,Left,440);
        text("Find the shortest path, Save time \xE2\x80\x93 Avoid traffic \xE2\x80\x93 Optimize route",95,47,13,dim());

        const char* tabs[4]={"Trung tâm Q1","Sân bay - Q1","Thủ Đức - Q1","Miền Tây - PMH"};
        const float tx[4]={560,734,907,1080},tw[4]={163,162,162,171};
        for(int i=0;i<4;++i) {
            bool on=mapId==i;
            box(tx[i],16,tw[i],45,rgb(on?CYAN:th().card,on?45:255),rgb(on?CYAN:th().border),7,on?1.5f:1);
            text(tabs[i],tx[i]+tw[i]/2,28,15,ink(),true,Center);
            hot(tx[i],16,tw[i],45,[this,i]{ loadMap(i); });
        }

        float x=w-253;
        box(x,17,42,42,rgb(th().card),rgb(th().border),9);
        circle(x+21,38,10,ink()); circle(x+26,34,9,rgb(th().card));
        hot(x,17,42,42,[this]{ darkTheme=!darkTheme; });
        x=w-187;
        box(x,17,42,42,rgb(th().card),rgb(th().border),9);
        for(int i=0;i<8;++i) {
            float a=(float)(i*PI/4);
            line(x+21+9*std::cos(a),38+9*std::sin(a),x+21+12*std::cos(a),38+12*std::sin(a),ink(),3);
        }
        { gp::Pen ring(ink(),2); g->DrawEllipse(&ring,x+13,30.0f,16.0f,16.0f); g->DrawEllipse(&ring,x+18,35.0f,6.0f,6.0f); }
        hot(x,17,42,42,[this]{ settingsMenu(); });

        line(w-124,18,w-124,58,rgb(th().border),1);
        SYSTEMTIME now={}; GetLocalTime(&now);
        char clock[16],date[24];
        std::snprintf(clock,sizeof(clock),"%02u:%02u",(unsigned)now.wHour,(unsigned)now.wMinute);
        std::snprintf(date,sizeof(date),"%02u/%02u/%04u",(unsigned)now.wDay,(unsigned)now.wMonth,(unsigned)now.wYear);
        text(clock,w-33,18,18,ink(),false,Right);
        text(date,w-33,45,13,dim(),false,Right);
    }

    void drawPlanner() {
        const auto saved = g->Save();
        g->TranslateTransform(0.0f,140.0f);
        auto hot = [this](float x,float y,float w,float h,std::function<void()> action) { this->hot(x,y+140,w,h,std::move(action)); };
        panel(14,97,322,430);
        pin(49,123,CYAN);
        text("ROUTE PLANNER",71,118,13,rgb(CYAN),true);
        text("Traffic Route Lab",37,146,23,ink(),true);
        text(realMap?"Illustrative network on OSM":"Imported graph  /  weights in km",37,178,14,rgb(CYAN),true);
        text("Simulated traffic. Right-click a road to edit.",37,205,13,dim(),false,Left,285);
        text("Use Travel time to route around delays.",37,224,13,dim(),false,Left,285);

        for(int k=0;k<2;++k) {
            float y=k==0?256.0f:320.0f;
            int id=k==0?source:target;
            unsigned color=k==0?GREEN:RED;
            text(k==0?"FROM":"TO",24,y+8,11,rgb(color),true,Left,48);
            box(76,y,206,53,rgb(th().card),rgb(mode==(k==0?SetS:SetT)?color:th().border),6);
            circle(96,y+25,13,rgb(color));
            text(valid(id)?nodeName(id):"?",96,y+16,13,rgb(0xFFFFFF),true,Center);
            text(valid(id)?placeName(id):"Choose a place",117,y+10,14,ink(),true,Left,158);
            text(!realMap?"Imported graph":(mapId==0?"Quận 1, TP. Hồ Chí Minh":"TP. Hồ Chí Minh"),
                 117,y+31,11,dim(),false,Left,158);
            hot(76,y,206,53,[this,k,y]{ choosePlace(k==0,76,y+194); });
        }
        box(290,298,32,38,rgb(th().card),rgb(th().border),6);
        line(301,309,301,324,ink(),1.5f); line(298,312,301,308,ink(),1.5f); line(304,312,301,308,ink(),1.5f);
        line(311,310,311,325,ink(),1.5f); line(308,322,311,326,ink(),1.5f); line(314,322,311,326,ink(),1.5f);
        hot(290,298,32,38,[this]{ std::swap(source,target); runDijkstra(); });

        auto dropdown=[&](const char* label,const std::string& value,float y) {
            text(label,24,y+8,11,ink(),true,Left,76);
            box(104,y,217,32,rgb(th().card),rgb(th().border),5);
            text(value,113,y+7,13,ink(),false,Left,180);
            line(300,y+13,305,y+18,ink(),1.5f); line(305,y+18,310,y+13,ink(),1.5f);
        };
        dropdown("METHOD",stopEarly?"Dijkstra (stop at target)":"Dijkstra Shortest Path",392);
        hot(104,392,217,32,[this]{
            int k=popup({"Dijkstra Shortest Path","Dijkstra (stop at target)"},104,565,stopEarly?1:0);
            if(k>=0) { stopEarly=k==1; runDijkstra(); }
        });
        dropdown("WEIGHT",useTime?"Travel time (min)":"Distance (km)",433);
        hot(104,433,217,32,[this]{
            int k=popup({"Distance (km)","Travel time (min)"},104,606,useTime?1:0);
            if(k>=0) { useTime=k==1; runDijkstra(); }
        });

        gp::GraphicsPath button; roundPath(button,gp::RectF(29,478,292,38),6);
        gp::LinearGradientBrush gradient(gp::PointF(29,0),gp::PointF(321,0),rgb(0x27C7BE),rgb(0x2D6FE6));
        g->FillPath(&gradient,&button);
        gp::PointF play[]={{113,490},{113,504},{125,497}};
        gp::Pen white(rgb(0xFFFFFF),1.8f); g->DrawPolygon(&white,play,3);
        text("RUN ALGORITHM",136,488,14,rgb(0xFFFFFF),true);
        hot(29,478,292,38,[this]{ runDijkstra(); });
        g->Restore(saved);
    }

    void drawSteps() {
        const auto saved = g->Save();
        g->TranslateTransform(0.0f,140.0f);
        auto hot = [this](float x,float y,float w,float h,std::function<void()> action) { this->hot(x,y+140,w,h,std::move(action)); };
        float bottom=(float)H-167;
        panel(14,535,322,bottom-535);
        text("STEPS",29,547,13,rgb(CYAN),true,Left,147);
        const char* labels[3]={"Step",autoPlay?"Pause":"Auto","Reset"};
        for(int i=0;i<3;++i) {
            float x=184+i*49.0f;
            box(x,543,45,23,rgb(i==1&&autoPlay?CYAN:th().card,i==1&&autoPlay?60:255),rgb(th().border),5);
            text(labels[i],x+22.5f,547,11,ink(),true,Center);
            hot(x,543,45,23,[this,i]{
                if(i==0)stepForward(); else if(i==1)toggleAuto(); else { resetAlgo(); status="Algorithm reset."; }
            });
        }

        bool done=finished()&&!path().empty();
        float resultTop=bottom-90;
        int rows=std::max(1,(int)((resultTop-572)/40));
        std::vector<int> visits=visitStates();
        if(states.empty())text("Press Run Algorithm, Step or Auto.",29,582,13,dim());
        int current=0;
        for(int i=0;i<(int)visits.size();++i)if(visits[i]<=step)current=i;
        int maxStart=std::max(0,(int)visits.size()-rows);
        int start=stepScroll>=0?std::min(stepScroll,maxStart):std::max(0,std::min(current-rows+1,maxStart));
        for(int row=0;row<rows&&start+row<(int)visits.size();++row) {
            int i=start+row,index=visits[i];
            float y=572+row*40.0f;
            const State& s=states[index];
            int node=i==0?source:s.current;
            if(!valid(node))continue;
            bool isTarget=i>0&&node==target,future=index>step;
            unsigned color=i==0?GREEN:(isTarget?RED:BLUE);
            int alpha=future?90:255;
            if(row+1<rows&&i+1<(int)visits.size())line(45,y+26,45,y+40,rgb(color,alpha/2+40),2);
            circle(45,y+13,13,rgb(color,alpha),index==step?rgb(0xFFFFFF):rgb(color,60),2);
            text(std::to_string(i+1),45,y+5,12,rgb(0xFFFFFF,alpha),true,Center);
            std::string title=i==0?"Start at ":(isTarget?"Reach ":"Visit ");
            text(title+placeName(node)+" ("+nodeName(node)+")",74,y+1,13,
                 isTarget?rgb(RED,alpha):ink(alpha),true,Left,245);
            text((isTarget?"Total: ":"Cost: ")+number(s.d[node],2)+unit(),74,y+20,11,rgb(th().muted,alpha));
            hot(29,y,292,38,[this,index]{ step=index; autoPlay=false; });
        }

        box(29,resultTop,292,75,rgb(GREEN,done?38:16),rgb(GREEN,done?200:80),7);
        circle(61,resultTop+37,14,rgb(GREEN,done?255:110));
        line(55,resultTop+37,59,resultTop+42,rgb(0xFFFFFF),2.5f);
        line(59,resultTop+42,68,resultTop+32,rgb(0xFFFFFF),2.5f);
        if(done) {
            text("Optimal route found!",89,resultTop+17,14,rgb(GREEN),true);
            text(totals(comparison.after),
                 89,resultTop+43,12,ink(),false,Left,225);
        } else {
            bool unreachable=finished();
            text(unreachable?"Target is unreachable":"Ready to route",89,resultTop+17,14,rgb(GREEN),true);
            text(unreachable?"Add a road to connect it.":"Run the algorithm to see the result.",89,resultTop+43,11,ink());
        }
        g->Restore(saved);
    }

    void drawToolbar() {
        float right=(float)W-354;
        panel(350,97,right-350,71);
        const char* labels[5]={"Add Place","Add Road","Set Start","Set Target","Clear All"};
        const float x[5]={364,529,697,835,974},w[5]={155,157,127,128,120};
        const unsigned color[5]={CYAN,ORANGE,GREEN,RED,RED};
        const Mode modes[5]={AddV,AddE,SetS,SetT,Select};
        for(int i=0;i<5;++i) {
            bool on=i<4&&mode==modes[i];
            box(x[i],105,w[i],47,rgb(on?color[i]:th().card,on?45:255),rgb(on?color[i]:th().border),6);
            float ix=x[i]+26,iy=128;
            if(i<2) {
                gp::Pen ring(rgb(color[i]),2); g->DrawEllipse(&ring,ix-9,iy-9,18.0f,18.0f);
                line(ix-4,iy,ix+4,iy,rgb(color[i]),2); line(ix,iy-4,ix,iy+4,rgb(color[i]),2);
                float px=x[i]+w[i]-16;
                line(px-6,iy,px+6,iy,ink(),1.5f); line(px,iy-6,px,iy+6,ink(),1.5f);
            } else if(i<4)flag(ix-7,iy-9,color[i]);
            else {
                gp::Pen pen(rgb(RED),1.8f); g->DrawRectangle(&pen,ix-6,iy-5,12.0f,14.0f);
                line(ix-9,iy-5,ix+9,iy-5,rgb(RED),2); line(ix-3,iy-9,ix+3,iy-9,rgb(RED),2);
            }
            text(labels[i],x[i]+38,120,14,ink(),true,Left,w[i]-(i<2?65:42));
            hot(x[i],105,w[i],47,[this,i,modes]{
                first=-1; askingWeight=false;
                if(i==4) { clearAll(); return; }
                mode=mode==modes[i]?Select:modes[i];
                const char* hints[4]={"Click the map to add a place.","Choose two places to add a road.",
                                      "Click a place to set the start.","Click a place to set the target."};
                status=mode==Select?"":hints[i];
            });
        }
        box(right-164,112,150,33,rgb(th().card),rgb(th().border),16);
        text(std::to_string(vs.size())+" places  \xE2\x80\xA2  "+std::to_string(es.size())+" roads",
             right-89,120,13,ink(),false,Center);
    }

    void drawTiles() {
        gp::RectF m=mapRect();
        int level=std::max(0,std::min(19,(int)std::lround(zoom)));
        double factor=std::pow(2.0,zoom-level),size=256*factor;
        double left=worldX(centerLon,zoom)-m.Width/2,top=worldY(centerLat,zoom)-m.Height/2;
        gp::ImageAttributes attributes;
        attributes.SetWrapMode(gp::WrapModeTileFlipXY);
        if(darkTheme) {
            gp::ColorMatrix matrix={{{-0.096f,-0.126f,-0.165f,0,0},{-0.2006f,-0.2478f,-0.3245f,0,0},
                                     {-0.0374f,-0.0462f,-0.0605f,0,0},{0,0,0,1,0},{0.34f,0.46f,0.63f,0,1}}};
            attributes.SetColorMatrix(&matrix);
        }
        int count=1<<level;
        for(int ty=(int)std::floor(top/size);ty<=(int)std::floor((top+m.Height)/size);++ty)
        for(int tx=(int)std::floor(left/size);tx<=(int)std::floor((left+m.Width)/size);++tx) {
            if(ty<0||ty>=count)continue;
            int wx=((tx%count)+count)%count;
            std::string id=std::to_string(level)+"_"+std::to_string(wx)+"_"+std::to_string(ty);
            auto found=tiles.find(id);
            if(found==tiles.end()) {
                net.request({id,"https://a.tile.openstreetmap.fr/hot/"+std::to_string(level)+"/"+
                             std::to_string(wx)+"/"+std::to_string(ty)+".png","data\\tiles\\"+id+".png",false});
                continue;
            }
            gp::Image* image=found->second->image.get();
            gp::RectF destination((gp::REAL)(m.X+tx*size-left),(gp::REAL)(m.Y+ty*size-top),
                                  (gp::REAL)size+0.6f,(gp::REAL)size+0.6f);
            g->DrawImage(image,destination,0,0,(gp::REAL)image->GetWidth(),(gp::REAL)image->GetHeight(),
                         gp::UnitPixel,&attributes);
        }
    }

    void drawMap() {
        gp::RectF m=mapRect();
        gp::GraphicsPath frame; roundPath(frame,m,9);
        gp::SolidBrush background(rgb(th().mapBg)); g->FillPath(&background,&frame);
        gp::GraphicsState saved=g->Save();
        g->SetClip(m);
        if(realMap)drawTiles();
        else {
            for(float x=m.X+24;x<m.GetRight();x+=48)line(x,m.Y,x,m.GetBottom(),rgb(th().grid),1);
            for(float y=m.Y+24;y<m.GetBottom();y+=48)line(m.X,y,m.GetRight(),y,rgb(th().grid),1);
        }

        std::vector<int> route=finished()?path():std::vector<int>();
        std::set<int> onRoute;
        for(size_t i=1;i<route.size();++i)onRoute.insert(edgeIndex(route[i-1],route[i]));
        std::vector<std::vector<gp::PointF>> shapes;
        for(const auto& e:es)shapes.push_back(edgeShape(e));
        for(int pass=0;pass<2;++pass)for(int i=0;i<(int)es.size();++i) {
            bool chosen=onRoute.count(i)!=0;
            if(chosen!=(pass==1))continue;
            auto view=describeRoad(es[i],routingMode());
            if(chosen)polyline(shapes[i],rgb(routeColor),12);
            else if(es[i].closed || i==selectedRoad)polyline(shapes[i],rgb(0xDAE4FA),7);
            polyline(shapes[i],rgb(showTraffic||es[i].closed?view.color:BLUE),chosen?5:4);
        }
        // edge currently being relaxed
        if(!states.empty()&&!finished()&&states[step].message.rfind("Relax",0)==0) {
            const State& s=states[step];
            for(int n=0;n<(int)vs.size();++n)
                if(s.parent[n]==s.current&&(step==0||states[step-1].d[n]!=s.d[n])) {
                    int k=edgeIndex(s.current,n);
                    if(k>=0)polyline(shapes[k],rgb(CYAN),5);
                }
        }
        for(int i=0;i<(int)es.size();++i) {
            if(!showCosts && realMap && i!=selectedRoad)continue;
            const auto& shape=shapes[i];
            size_t j=shape.size()/2;
            float x=(shape[j-1].X+shape[j].X)/2,y=(shape[j-1].Y+shape[j].Y)/2;
            box(x-36,y-10,72,19,rgb(th().card,245),rgb(i==selectedRoad?CYAN:th().border),5);
            text(costLabel(es[i]),x,y-8,11,ink(),true,Center,68);
        }

        const State* current=states.empty()?nullptr:&states[step];
        for(int i=0;i<(int)vs.size();++i) {
            gp::PointF p=project(vs[i].lat,vs[i].lon);
            bool visited=current&&current->done[i];
            unsigned accent=i==source?GREEN:(i==target?RED:BLUE);
            if(i==source||i==target||visited||i==first) {
                circle(p.X,p.Y,25,rgb(accent,40));
                circle(p.X,p.Y,21,rgb(accent,75));
            }
            circle(p.X,p.Y,18,rgb(i==source?0x123E30:(i==target?0x4A1C2B:(visited?0x1C3F78:0x13254A))),
                   rgb(i==first?CYAN:accent),3);
            text(nodeName(i),p.X,p.Y-10,15,rgb(0xFFFFFF),true,Center);

            std::string name=placeName(i);
            std::string distance=current?(std::isinf(current->d[i])?"INF":number(current->d[i],2)+unit())
                                        :(i==source?"0"+unit():"--");
            float width=std::max(78.0f,std::min(160.0f,(float)toWide(name).size()*7.2f+18));
            box(p.X-width/2,p.Y+24,width,40,rgb(th().card,225),rgb(th().border,150),6);
            text(name,p.X,p.Y+27,12,ink(),true,Center,width-8);
            text(distance,p.X,p.Y+44,12,ink(215),false,Center);
        }

        if(realMap) {
            text("\xC2\xA9 OpenStreetMap contributors \xC2\xB7 HOT" + std::string(useGeometry?"  /  OSRM shapes only":"  /  Illustrative links"),
                 m.GetRight()-12,m.GetBottom()-16,10,ink(170),false,Right);
        }
        g->Restore(saved);
        gp::Pen border(rgb(th().border)); g->DrawPath(&border,&frame);

        // zoom / recentre
        float x=m.X+22,y=m.Y+13;
        box(x,y,40,123,rgb(th().card,235),rgb(th().border),7);
        line(x,y+41,x+40,y+41,rgb(th().border)); line(x,y+82,x+40,y+82,rgb(th().border));
        line(x+13,y+21,x+27,y+21,ink(),2); line(x+20,y+14,x+20,y+28,ink(),2);
        line(x+13,y+62,x+27,y+62,ink(),2);
        { gp::Pen pen(ink(),1.8f); g->DrawEllipse(&pen,x+13,y+95,14.0f,14.0f); }
        circle(x+20,y+102,3,ink());
        line(x+20,y+91,x+20,y+95,ink()); line(x+20,y+109,x+20,y+113,ink());
        line(x+9,y+102,x+13,y+102,ink()); line(x+27,y+102,x+31,y+102,ink());
        float mx=m.X+m.Width/2,my=m.Y+m.Height/2;
        hot(x,y,40,41,[this,mx,my]{ zoomBy(0.5,mx,my); });
        hot(x,y+41,40,41,[this,mx,my]{ zoomBy(-0.5,mx,my); });
        hot(x,y+82,40,41,[this]{ fitView(); });

        if(showLegend) {
            float lx=m.GetRight()-165,ly=m.Y+13;
            box(lx,ly,152,showTraffic?181.0f:112.0f,rgb(th().card,246),rgb(th().border),8);
            text("Simulation",lx+15,ly+10,13,ink(),true);
            auto key=[&](int row,unsigned color,const std::string& label) {
                float yy=ly+44+row*23.0f;
                line(lx+15,yy,lx+33,yy,rgb(color),5);
                text(label,lx+43,yy-8,12,ink(),false,Left,104);
            };
            key(0,routeColor,"Optimal route");
            if(showTraffic)for(int i=0;i<4;++i)key(i+1,trafficColors[i],levelNames[i]);
            else key(1,BLUE,"Open roads");
            key(showTraffic?5:2,closedColor,"Closed");
        }

        // summary bar
        float sx=m.X+17,sy=m.GetBottom()-119,sw=m.Width-34;
        box(sx,sy,sw,101,rgb(th().card,242),rgb(th().border),9);
        if(finished()) {
            float col=sw/3;
            const auto& before=comparison.before;
            const auto& after=comparison.after;
            for(int i=0;i<2;++i) {
                const auto& summary=i?after:before;
                float left=sx+i*col+16;
                text(i?"CURRENT TRAFFIC":"BEFORE  /  ALL NORMAL",left,sy+12,13,ink(),true);
                text(pathText(summary),left,sy+36,16,ink(),true,Left,col-32);
                text(totals(summary),left,sy+65,14,ink(),false,Left,col-32);
                line(left+col-16,sy+13,left+col-16,sy+88,rgb(th().border));
            }
            float left=sx+2*col+16;
            std::string changed=before.nodes==after.nodes?"No":"Yes";
            if(after.nodes.empty())changed="Unavailable";
            text("Route changed? "+changed,left,sy+10,14,ink(),true,Left,col-32);
            text(difference(),left,sy+32,13,ink(),false,Left,col-32);
            text(originalNow(),left,sy+52,13,ink(),false,Left,col-32);
            text("Details and affected roads  >",left,sy+74,12,rgb(darkTheme?CYAN:BLUE),true);
            hot(sx,sy,sw,101,[this]{ showComparison(); });
        } else {
            text(states.empty()?"Run Dijkstra to compare routes.":"Playing recorded steps...",
                 sx+20,sy+34,17,ink(),true);
        }

        if(!status.empty()) {
            float width=std::min(520.0f,(float)toWide(status).size()*7.0f+30);
            box(m.X+m.Width/2-width/2,sy-38,width,28,rgb(th().card,240),rgb(CYAN,150),14);
            text(status,m.X+m.Width/2,sy-32,12,ink(),false,Center,width-16);
        }

        if(askingWeight) {
            float cx=m.X+m.Width/2,cy=m.Y+m.Height/2;
            box(cx-160,cy-65,320,130,rgb(th().panel),rgb(CYAN),10,1.5f);
            text("Road "+nodeName(pendingU)+" \xE2\x80\x93 "+nodeName(pendingV)+" length (km)",
                 cx,cy-50,14,ink(),true,Center);
            box(cx-90,cy-22,180,34,rgb(th().card),rgb(th().border),6);
            text(weightText+"|",cx,cy-15,16,ink(),false,Center);
            text("Enter = add    Esc = cancel",cx,cy+28,12,dim(),false,Center);
        }
    }

    void drawRight() {
        float x=(float)W-338,bottom=(float)H-27;
        panel(x,97,324,124);
        text("TRAFFIC SIMULATION",x+16,109,14,ink(),true);
        if(selectedRoad>=0 && selectedRoad<(int)es.size()) {
            const Edge& road=es[selectedRoad];
            auto view=describeRoad(road,routingMode());
            circle(x+22,143,5,rgb(view.color));
            text(roadName(road)+"   "+view.label+"   /   Weight "+costLabel(road),
                 x+35,134,13,ink(),true,Left,276);
            text(number(road.w,2)+" km   /   Normal "+number(view.cost.normalMinutes,2)+
                 " min   /   Now "+(road.closed?"closed":number(view.cost.minutes,2)+" min"),
                 x+16,154,12,dim(),false,Left,294);
        } else {
            text("Select a road to inspect its weight.",x+16,134,13,ink());
            text("All normal reopens every road.",x+16,154,12,dim());
        }
        for(int i=0;i<2;++i) {
            float left=x+16+i*150;
            box(left,179,141,31,rgb(th().card),rgb(i?GREEN:CYAN),6);
            text(i?"All normal":"Choose road",left+70,186,13,ink(),true,Center);
            hot(left,179,141,31,[this,i,left]{
                if(i==0)chooseRoad(left,211);
                else { restoreTraffic(es); showTraffic=true; runDijkstra(); }
            });
        }

        // distance table (flexible height, scroll with the mouse wheel)
        float extra=(bottom-914);
        float tableH=267+extra;
        panel(x,231,324,tableH);
        const State* current=states.empty()?nullptr:&states[step];
        text("DISTANCE TABLE",x+16,247,13,rgb(PURPLE),true);
        text("PLACE",x+20,281,12,ink(),true);
        text(useTime?"TIME (min)":"DIST (km)",x+90,281,12,ink(),true,Left,88);
        text("PREV",x+188,281,12,ink(),true);
        text("STATUS",x+246,281,12,ink(),true);
        int rows=std::max(1,(int)((tableH-78)/26));
        tableScroll=std::max(0,std::min(tableScroll,(int)vs.size()-rows));
        for(int row=0;row<rows&&row+tableScroll<(int)vs.size();++row) {
            int i=row+tableScroll;
            float y=303+row*26.0f;
            bool visited=current&&current->done[i];
            bool queued=current&&!visited&&!std::isinf(current->d[i]);
            unsigned tone=i==target?RED:(visited?GREEN:(queued?CYAN:th().text));
            box(x+12,y,300,24,rgb(th().card),rgb(th().border,110),4);
            text(nodeName(i),x+22,y+4,13,rgb(tone),true);
            text(current?number(current->d[i],2):(i==source?"0":"INF"),x+96,y+4,13,i==target?rgb(RED):ink());
            text(current&&current->parent[i]>=0?nodeName(current->parent[i]):"-",x+190,y+4,13,i==target?rgb(RED):ink());
            text(i==target?"TARGET":(visited?"VISITED":(queued?"QUEUED":"UNVISITED")),x+306,y+5,11,rgb(tone),true,Right);
        }

        float heapY=231+tableH+8;
        panel(x,heapY,324,102);
        text("MIN HEAP (Priority Queue)",x+18,heapY+11,13,rgb(CYAN),true);
        std::vector<std::pair<double,int>> heap;
        if(current) {
            std::vector<std::pair<double,int>> raw=current->heap;
            std::sort(raw.begin(),raw.end());
            std::set<int> seen;
            for(const auto& item:raw)   // hide stale (already settled / worse) entries
                if(!current->done[item.second]&&seen.insert(item.second).second)heap.push_back(item);
        }
        for(int i=0;i<std::min(3,(int)heap.size());++i) {
            text(std::to_string(i+1),x+22,heapY+35+i*20.0f,12,dim());
            text(nodeName(heap[i].second)+" ("+number(heap[i].first,2)+unit()+")",x+46,heapY+35+i*20.0f,12,ink(),i==0);
        }
        if(heap.empty())text(current?"Queue is empty":"Ready to run",x+22,heapY+42,12,dim());

        float logY=heapY+110;
        panel(x,logY,324,157);
        text("ALGORITHM LOG",x+18,logY+11,13,rgb(PURPLE),true);
        if(!current)text("Run Dijkstra to see updates.",x+18,logY+38,12,dim());
        else for(int i=std::max(0,step-5),row=0;i<=step;++i,++row) {
            std::string message=states[i].message;
            if(i==0)message="Initialize: Start at "+placeName(source)+" ("+nodeName(source)+")";
            bool last=i==step;
            text("\xE2\x80\xA2 "+message,x+16,logY+37+row*19.0f,12,last?rgb(GREEN):ink(),last,Left,298);
        }

        float resultY=logY+165;
        panel(x,resultY,324,bottom-resultY);
        {   // trophy
            float cx=x+36,cy=resultY+38;
            gp::Pen pen(rgb(ORANGE),2.6f);
            g->DrawArc(&pen,cx-13,cy-28,26.0f,42.0f,0,180);
            line(cx-13,cy-7,cx+13,cy-7,rgb(ORANGE),2.6f);
            g->DrawArc(&pen,cx-20,cy-6,14.0f,14.0f,90,180); g->DrawArc(&pen,cx+6,cy-6,14.0f,14.0f,270,180);
            line(cx,cy+14,cx,cy+22,rgb(ORANGE),2.6f); line(cx-11,cy+23,cx+11,cy+23,rgb(ORANGE),2.6f);
        }
        text("RESULT",x+70,resultY+16,13,rgb(CYAN),true);
        if(finished()) {
            const auto& route=comparison.after;
            text(route.nodes.empty()?"No route":totals(route),x+70,resultY+40,15,ink(),true,Left,238);
            text("Delays on route   "+affectedText(route.affectedEdges),x+18,resultY+68,13,ink(),false,Left,290);
            text("All affected   "+affectedText(comparison.affectedEdges),x+18,resultY+89,13,ink(),false,Left,290);
            text("Click for details  >",x+18,resultY+109,12,rgb(darkTheme?CYAN:BLUE),true);
            hot(x,resultY,324,bottom-resultY,[this]{ showComparison(); });
        } else {
            text("Awaiting final step",x+70,resultY+40,16,dim(),true);
        }
    }

    // Team information, using the existing theme and UTF-8 text renderer.
    void drawTeam() {
        const float y=97;
        panel(14,y,322,132);
        text(u8"NHÓM 1 | THÀNH VIÊN",29,y+10,14,rgb(CYAN),true);
        text(u8"MSSV",29,y+33,12,dim(),true);
        text(u8"Họ và tên",126,y+33,12,dim(),true);
        line(29,y+51,321,y+51,rgb(th().border),1);
        const char* ids[]={"23110014","22110056","24110901"};
        const char* names[]={u8"Ngô Thành Đạt",u8"Lê Minh Ngọc",u8"Đào Duy Anh"};
        for(int i=0;i<3;++i) {
            float rowY=y+56+i*23.0f;
            text(ids[i],29,rowY,13,ink(),true,Left,90);
            text(names[i],126,rowY,14,ink(),false,Left,190);
        }
    }

    void draw() {
        hots.clear();
        gp::SolidBrush background(rgb(th().bg));
        g->FillRectangle(&background,0.0f,0.0f,(float)W,(float)H);
        drawMap();
        drawBanner();
        drawTeam();
        drawPlanner();
        drawSteps();
        drawToolbar();
        drawRight();
    }
