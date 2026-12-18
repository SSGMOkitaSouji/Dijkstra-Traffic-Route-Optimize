#include "dijkstra.h"

#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <queue>
#include <sstream>

namespace {

struct MinHeap : std::priority_queue<std::pair<double,int>,
                                     std::vector<std::pair<double,int>>,
                                     std::greater<std::pair<double,int>>> {
    const std::vector<std::pair<double,int>>& values() const { return this->c; }
};

std::string nodeName(int id) {
    if(id<26)return std::string(1,(char)('A'+id));
    return std::string(1,(char)('A'+id%26))+std::to_string(id/26);
}

std::string distanceText(double value) {
    if(std::isinf(value))return "INF";
    std::ostringstream out;
    out<<std::setprecision(5)<<value;
    return out.str();
}

}

std::vector<State> calculateDijkstra(int nodeCount,const std::vector<Edge>& edges,
                                     int source,int target,bool stopAtTarget) {
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<std::vector<std::pair<int,double>>> adjacent(nodeCount);
    for(const auto& edge:edges) {
        adjacent[edge.u].push_back({edge.v,edge.w});
        adjacent[edge.v].push_back({edge.u,edge.w});
    }

    std::vector<State> states;
    State state;
    state.d.assign(nodeCount,inf);
    state.parent.assign(nodeCount,-1);
    state.done.assign(nodeCount,false);
    state.d[source]=0;
    state.message="Initialize: distance("+nodeName(source)+")=0; all others=INF.";

    MinHeap queue;
    queue.push({0,source});
    state.heap=queue.values();
    states.push_back(state);

    while(!queue.empty()) {
        auto [distance,node]=queue.top();
        queue.pop();
        if(state.done[node]||distance>state.d[node])continue;
        state.done[node]=true;
        state.current=node;
        state.heap=queue.values();
        state.message="Visit "+nodeName(node)+".";
        states.push_back(state);
        if(stopAtTarget&&node==target)break;

        for(auto [neighbor,weight]:adjacent[node]) {
            if(!state.done[neighbor]&&state.d[node]+weight<state.d[neighbor]) {
                state.d[neighbor]=state.d[node]+weight;
                state.parent[neighbor]=node;
                queue.push({state.d[neighbor],neighbor});
                state.current=node;
                state.heap=queue.values();
                state.message="Relax "+nodeName(node)+" -> "+nodeName(neighbor)+
                    "; distance("+nodeName(neighbor)+") = "+
                    distanceText(state.d[neighbor])+".";
                states.push_back(state);
            }
        }
    }

    state.current=-1;
    state.heap.clear();
    state.message=std::isinf(state.d[target])?
        "Finished: target is unreachable.":"Finished: shortest path found.";
    states.push_back(state);
    return states;
}
