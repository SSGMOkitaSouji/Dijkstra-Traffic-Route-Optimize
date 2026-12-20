#include "traffic_view.h"
#include "dijkstra.h"
#include "graph_io.h"
#include "map_data.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>

using Path=std::vector<int>;
constexpr auto timeMode=RoutingMode::Time;
constexpr auto distanceMode=RoutingMode::Distance;
bool near(double a,double b) { return std::abs(a-b)<1e-9; }

template<class F> void rejects(F operation) {
    try { operation(); }
    catch(const std::invalid_argument&) { return; }
    assert(false && "invalid input accepted");
}

int main() {
    std::vector<Edge> edges{{0,1,1},{1,3,1},{0,2,1.5},{2,3,1.5}};
    auto route=[&](RoutingMode mode=timeMode) {
        auto states=calculateDijkstra(4,edges,0,3,false,mode);
        return reconstructPath(states.back(),0,3);
    };
    const Path a{0,1,3}, b{0,2,3};
    const unsigned colors[]{0x24BD72,0xF5D92F,0xFF882D,0xF34650};
    const double times[]{3,4.8,10,24};
    for(int level=0;level<4;++level) {
        Edge e{0,1,2,level};
        auto view=describeRoad(e,timeMode);
        assert(view.color==colors[level] && view.color!=routeColor);
        assert(near(view.cost.weight,times[level]));
        assert(near(describeRoad(e,distanceMode).cost.weight,2));
        e.closed=true;
        auto closed=describeRoad(e,distanceMode);
        assert(closed.color==0x505865 && std::isinf(closed.cost.weight));
    }
    assert(route()==a);
    assert(near(roadCost(edges[0],timeMode).weight,1.5));
    edges[0].traffic=2;
    assert(near(roadCost(edges[0],timeMode).weight,5) && edges[0].w==1);
    assert(route()==b && route(distanceMode)==a);
    auto compare=[&] {
        Graph graph{std::vector<Node>(4),edges};
        auto states=calculateDijkstra(4,edges,0,3,true,timeMode);
        return compareRoutes(graph,0,3,timeMode,states.back());
    };
    auto result=compare();
    assert(result.before.nodes==a && result.after.nodes==b);
    assert(near(result.before.minutes,3) && near(result.after.minutes,4.5));
    assert(near(result.originalMinutesNow,6.5));
    assert(result.affectedEdges==Path{0} && result.after.affectedEdges.empty());
    edges[2].traffic=3;
    assert(near(roadCost(edges[2],timeMode).minutes,18));
    assert(route()==a);
    edges[0].closed=true;
    assert(route()==b && route(distanceMode)==b);
    assert(std::isinf(compare().originalMinutesNow));
    edges[2].closed=true;
    assert(compare().after.nodes.empty());
    assert(route().empty() && route(distanceMode).empty());
    restoreTraffic(edges);
    assert(route()==a);
    rejects([]{ calculateDijkstra(0,{},0,0); });
    rejects([]{ calculateDijkstra(2,{{0,2,1}},0,1); });
    rejects([]{ roadCost({0,1,-1},timeMode); });
    rejects([]{ roadCost({0,1,1},timeMode,{0,25,12,5}); });
    std::ifstream csv("sample.csv"),txt("data/graph.txt");
    assert(readGraph(csv,true).graph.edges.size()==5);
    assert(readGraph(txt,false).graph.edges.size()==11);
    for(int i=0;i<4;++i) {
        MapPreset p;
        assert(getMapPreset(i,p));
        auto states=calculateDijkstra(7,p.graph.edges,0,6);
        const double expected[]{3.2,8.4,20.2,15};
        assert(near(states.back().d[6],expected[i]));
    }
    std::cout<<"PASS routing, validation, imports and four presets\n";
}
