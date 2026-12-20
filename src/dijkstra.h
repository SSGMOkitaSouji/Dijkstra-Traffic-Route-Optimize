#pragma once

#include "traffic.h"

std::vector<State> calculateDijkstra(int nodeCount,const std::vector<Edge>& edges,
                                     int source,int target,bool stopAtTarget=false,
                                     RoutingMode mode=RoutingMode::Distance,
                                     const TrafficProfile& profile=simulationSpeeds);

std::vector<int> reconstructPath(const State& finalState,int source,int target);
