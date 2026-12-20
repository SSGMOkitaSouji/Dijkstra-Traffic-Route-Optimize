#include "dijkstra.h"

#include <algorithm>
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
                                     int source,int target,bool stopAtTarget,RoutingMode mode,
                                     const TrafficProfile& profile) {
    auto valid=[&](int id){ return id>=0 && id<nodeCount; };
    if(!valid(source)||!valid(target))throw std::invalid_argument("Invalid source or target");
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<std::vector<std::pair<int,double>>> adjacent(nodeCount);
    for(const auto& edge:edges) {
        if(!valid(edge.u)||!valid(edge.v)||edge.u==edge.v)
            throw std::invalid_argument("Invalid road endpoints");
        double weight=roadCost(edge,mode,profile).weight;
        if(edge.closed)continue;
        adjacent[edge.u].push_back({edge.v,weight});
        adjacent[edge.v].push_back({edge.u,weight});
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
            if(state.done[neighbor])continue;
            double candidate=state.d[node]+weight;
            if(!std::isfinite(candidate))throw std::overflow_error("Path cost overflow");
            if(candidate<state.d[neighbor]) {
                state.d[neighbor]=candidate;
                state.parent[neighbor]=node;
                queue.push({state.d[neighbor],neighbor});
                state.current=node;
                state.heap=queue.values();
                state.message="Relax "+nodeName(node)+" -> "+nodeName(neighbor)+
                    "; cost("+nodeName(neighbor)+") = "+
                    distanceText(state.d[neighbor])+(mode==RoutingMode::Time?" min.":" km.");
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

std::vector<int> reconstructPath(const State& state,int source,int target) {
    const int n=static_cast<int>(state.d.size());
    if(source<0 || source>=n || target<0 || target>=n ||
       state.parent.size()!=state.d.size() || !std::isfinite(state.d[target]))return {};
    std::vector<int> path;
    for(int id=target;id>=0 && id<n && (int)path.size()<n;id=state.parent[id]) {
        path.push_back(id);
        if(id==source) {
            std::reverse(path.begin(),path.end());
            return path;
        }
    }
    return {};
}
