#include "dijkstra.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <queue>
#include <set>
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
                                     const TrafficProfile& profile,bool recordSteps) {
    auto valid=[&](int id){ return id>=0 && id<nodeCount; };
    if(!valid(source)||!valid(target))throw std::invalid_argument("Invalid source or target");
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<std::vector<std::pair<int,double>>> adjacent(nodeCount);
    std::set<std::pair<int,int>> roads;
    for(const auto& edge:edges) {
        if(!valid(edge.u)||!valid(edge.v)||edge.u==edge.v)
            throw std::invalid_argument("Invalid road endpoints");
        if(!roads.insert(std::minmax(edge.u,edge.v)).second)
            throw std::invalid_argument("Duplicate road endpoints");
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
    if(recordSteps)state.heap=queue.values();
    if(recordSteps)states.push_back(state);

    while(!queue.empty()) {
        auto [distance,node]=queue.top();
        queue.pop();
        if(state.done[node]||distance>state.d[node])continue;
        state.done[node]=true;
        state.current=node;
        if(recordSteps)state.heap=queue.values();
        state.message="Visit "+nodeName(node)+".";
        if(recordSteps)states.push_back(state);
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
                if(recordSteps)state.heap=queue.values();
                state.message="Relax "+nodeName(node)+" -> "+nodeName(neighbor)+
                    "; cost("+nodeName(neighbor)+") = "+
                    distanceText(state.d[neighbor])+(mode==RoutingMode::Time?" min.":" km.");
                if(recordSteps)states.push_back(state);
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

namespace {
RouteSummary summarize(const std::vector<Edge>& edges,const std::vector<int>& path,
                       const TrafficProfile& profile) {
    RouteSummary result;
    result.nodes=path;
    for(size_t i=1;i<path.size();++i) {
        int u=path[i-1],v=path[i];
        auto road=std::find_if(edges.begin(),edges.end(),[&](const Edge& e) {
            return (e.u==u && e.v==v) || (e.u==v && e.v==u);
        });
        if(road==edges.end())throw std::invalid_argument("Path contains missing road");
        result.km+=road->w;
        result.minutes+=roadCost(*road,RoutingMode::Time,profile).minutes;
        if(road->traffic || road->closed)result.affectedEdges.push_back(int(road-edges.begin()));
    }
    return result;
}
}

RouteComparison compareRoutes(const Graph& graph,int source,int target,RoutingMode mode,
                              const State& finalState,const TrafficProfile& profile) {
    RouteComparison result;
    auto normal=graph.edges;
    restoreTraffic(normal);
    auto baseline=calculateDijkstra((int)graph.nodes.size(),normal,source,target,true,mode,profile,false);
    result.before=summarize(normal,reconstructPath(baseline.back(),source,target),profile);
    result.after=summarize(graph.edges,reconstructPath(finalState,source,target),profile);
    result.originalMinutesNow=summarize(graph.edges,result.before.nodes,profile).minutes;
    for(int i=0;i<(int)graph.edges.size();++i)
        if(graph.edges[i].traffic || graph.edges[i].closed)result.affectedEdges.push_back(i);
    return result;
}
