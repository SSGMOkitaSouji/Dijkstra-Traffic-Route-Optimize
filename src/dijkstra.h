#pragma once

#include "traffic.h"

std::vector<State> calculateDijkstra(int nodeCount,const std::vector<Edge>& edges,
                                     int source,int target,bool stopAtTarget=false,
                                     RoutingMode mode=RoutingMode::Distance,
                                     const TrafficProfile& profile=simulationSpeeds,
                                     bool recordSteps=true);

std::vector<int> reconstructPath(const State& finalState,int source,int target);

struct RouteSummary {
    std::vector<int> nodes;
    double km=0;
    double minutes=0;
    std::vector<int> affectedEdges;
};

struct RouteComparison {
    RouteSummary before,after;
    double originalMinutesNow=0;
    std::vector<int> affectedEdges;
};

// The final state must come from the same graph, mode and endpoints.
RouteComparison compareRoutes(const Graph& graph,int source,int target,RoutingMode mode,
                              const State& finalState,const TrafficProfile& profile=simulationSpeeds);
