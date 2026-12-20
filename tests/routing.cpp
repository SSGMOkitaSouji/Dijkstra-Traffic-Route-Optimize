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
    // Validate simulation parameters, endpoints, disconnection, ties and replay.
    rejects([]{ calculateDijkstra(2,{{0,1,1},{1,0,2}},0,1); });
    rejects([]{ calculateDijkstra(2,{},0,2); });
    rejects([]{ roadCost({0,1,NAN},timeMode); });
    rejects([]{ roadCost({0,1,1,4},timeMode); });
    rejects([]{ roadCost({0,1,1,2},distanceMode,{40,25,-1,5}); });
    assert(near(roadCost({0,1,2,2},timeMode,{40,25,10,5}).minutes,12));
    auto single=calculateDijkstra(1,{},0,0,true);
    assert(reconstructPath(single.back(),0,0)==Path{0});
    auto isolated=calculateDijkstra(3,{{0,1,0}},0,2);
    assert(isolated.back().d[1]==0 && std::isinf(isolated.back().d[2]));
    assert(reconstructPath(isolated.back(),0,2).empty());
    auto replay=calculateDijkstra(4,edges,0,3,false,timeMode);
    assert(replay.front().heap.size()==1 && replay.front().d[0]==0);
    assert(replay[1].done[0] && replay[2].parent[1]==0);
    assert(near(replay[2].d[1],1.5) && replay.back().heap.empty());
    auto early=calculateDijkstra(4,edges,0,1,true);
    assert(early.back().done[1] && !early.back().done[2]);
    auto tie=calculateDijkstra(4,{{0,2,1},{2,3,1},{0,1,1},{1,3,1}},0,3);
    assert(reconstructPath(tie.back(),0,3)==a);

    std::istringstream quoted("\xef\xbb\xbfsource,target,cost\r\n# test\n\"0\",2,1.5\n");
    auto sparse=readGraph(quoted,true);
    assert(sparse.graph.nodes.size()==3 && sparse.graph.edges[0].w==1.5);
    for(auto row:{"0,0,2","0,200,1","0,1,-1","0,1,nan","0,1,5\n1,0,2","0,1,2x"}) {
        std::istringstream input(row);
        rejects([&]{ readGraph(input,true); });
    }
    const std::string base="2\n10 20\n30 40\n1\n0 1 0.125\n0 1\n";
    const std::string geo="GEO\n10 106 Bến Thành\n11 107 Bạch Đằng\n";
    for(int i=0;i<3;++i) {
        std::istringstream old(base+geo+std::to_string(i));
        auto file=readGraph(old,false);
        assert(file.legacy && file.geographic && file.graph.edges[0].traffic==i);
        file.graph.edges[0].closed=true;
        file.graph.edges[0].traffic=3;
        for(bool map:{true,false}) {
            std::stringstream saved;
            writeGraph(saved,file.graph,0,1,map,file.names);
            auto loaded=readGraph(saved,false);
            auto e=loaded.graph.edges.at(0);
            assert(loaded.geographic==map && !loaded.legacy);
            assert(e.closed && e.traffic==3 && e.w==0.125);
            if(map)assert(loaded.names==file.names);
        }
    }
    for(auto tail:{geo+"3",geo+"-1",std::string("XY2\n2 7"),std::string("GEO2\n")}) {
        std::istringstream bad(base+tail);
        rejects([&]{ readGraph(bad,false); });
    }
    // Run the six demonstration scenarios directly from the shipped file.
    std::ifstream demo("data/demo.txt");
    auto network=readGraph(demo,false).graph;
    auto scenario=[&](char id,Path expected,double minutes) {
        auto states=calculateDijkstra(4,network.edges,0,3,false,timeMode);
        auto comparison=compareRoutes(network,0,3,timeMode,states.back());
        assert(comparison.before.nodes==a && comparison.after.nodes==expected);
        assert(near(comparison.after.minutes,minutes));
        std::cout<<id<<"  ";
        for(auto node:comparison.after.nodes)std::cout<<char('A'+node);
        std::cout<<"  "<<comparison.after.km<<" km  "<<comparison.after.minutes<<" min\n";
    };
    scenario('A',a,3);
    network.edges[0].traffic=1;
    scenario('B',a,3.9);
    network.edges[0].traffic=3;
    scenario('C',b,4.5);
    restoreTraffic(network.edges);
    network.edges[0].closed=true;
    scenario('D',b,4.5);
    restoreTraffic(network.edges);
    network.edges[0].traffic=2;
    network.edges[2].traffic=1;
    scenario('E',b,5.85);
    restoreTraffic(network.edges);
    scenario('F',a,3);
    std::cout<<"PASS routing, validation, imports and four presets\n";
}
