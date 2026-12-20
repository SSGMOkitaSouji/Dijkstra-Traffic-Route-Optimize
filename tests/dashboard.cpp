// Build this test instead of main.cpp and graphics_ui.cpp. Render the same
// Win32 dashboard into a bitmap without opening windows or downloading tiles.
#include "../src/graphics_ui.cpp"
#include <cassert>
#include <iostream>

namespace {
struct DashboardTest {
    App app;
    void capture(const wchar_t* path,unsigned expected) {
        gp::Bitmap image(1672,941,PixelFormat32bppARGB);
        {
            gp::Graphics graphics(&image);
            graphics.SetSmoothingMode(gp::SmoothingModeAntiAlias);
            graphics.SetTextRenderingHint(gp::TextRenderingHintAntiAlias);
            app.g=&graphics;
            app.draw();
            app.g=nullptr;
        }
        // Sample a quarter of the way along A-B, away from labels.
        auto shape=app.edgeShape(app.es[0]);
        auto a=shape.front(),b=shape.back();
        gp::Color color;
        assert(image.GetPixel((int)std::lround((3*a.X+b.X)/4),
                              (int)std::lround((3*a.Y+b.Y)/4),&color)==gp::Ok);
        assert((color.GetValue()&0xffffff)==expected);
        CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        assert(image.Save(path,&png,nullptr)==gp::Ok);
    }
    void run() {
        app.load("data/demo.txt");
        assert(app.vs.size()==4 && !app.realMap);
        app.useTime=true;
        app.selectedRoad=0;
        app.runDijkstra();
        assert(app.costLabel(app.es[0])=="1.5 min");
        capture(L"normal.png",0x24BD72);
        app.stepForward();
        assert(app.step==0 && !app.finished());
        app.toggleAuto();
        app.proc(nullptr,WM_TIMER,1,0);
        assert(app.autoPlay && app.step==1);
        app.applyRoadAction(0,2);
        assert(!app.autoPlay && app.finished() && app.costLabel(app.es[0])=="5 min");
        assert(app.pathText(app.comparison.after)=="A > C > D");
        capture(L"heavy.png",0xFF882D);
        app.applyRoadAction(0,1);
        assert(app.costLabel(app.es[0])=="2.4 min");
        capture(L"moderate.png",0xF5D92F);
        app.applyRoadAction(0,3);
        assert(app.costLabel(app.es[0])=="12 min");
        capture(L"severe.png",0xF34650);
        app.applyRoadAction(0,2);
        app.applyRoadAction(0,4);
        assert(app.costLabel(app.es[0])=="Closed");
        capture(L"closed.png",0x505865);
        app.applyRoadAction(0,4);
        assert(!app.es[0].closed && app.es[0].traffic==2);
        app.mouseDown(1550,194); // All normal
        assert(app.finished() && app.pathText(app.comparison.after)=="A > B > D");
        app.resetAlgo();
        assert(app.states.empty() && app.path().empty());
        app.addPlace(500,400);
        app.mode=App::AddE;
        app.placeClicked(0); app.placeClicked(4);
        app.weightText="1.25"; app.confirmWeight();
        assert(app.es.size()==5 && app.es.back().w==1.25);
        app.removePlace(4);
        assert(app.es.size()==4 && app.target==-1);
        app.runDijkstra();
        assert(app.states.empty());
    }
};
}

int main() {
    gp::GdiplusStartupInput input;
    ULONG_PTR token=0;
    if(gp::GdiplusStartup(&token,&input,nullptr)!=gp::Ok)return 1;
    DashboardTest{}.run();
    gp::GdiplusShutdown(token);
    std::cout<<"PASS dashboard rendering, playback, edits and reset\n";
}
