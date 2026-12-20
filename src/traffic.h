#pragma once
#include "graph.h"
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

enum class RoutingMode { Distance, Time };
using TrafficProfile = std::array<double,4>;
inline constexpr TrafficProfile simulationSpeeds{40,25,12,5};
inline constexpr const char* levelNames[]{"Normal","Moderate","Heavy","Severe"};

inline int legacyTraffic(int level) {
    // Preserve relative severity of low/medium/high, recalibrate speeds.
    constexpr int mapping[]{0,1,2};
    if(level<0 || level>2)throw std::invalid_argument("Invalid legacy traffic");
    return mapping[level];
}

inline void restoreTraffic(std::vector<Edge>& edges) {
    for(auto& edge:edges) {
        edge.traffic=0;
        edge.closed=false;
    }
}

struct RoadCost {
    double speedKmh, normalMinutes, minutes, weight;
};

inline RoadCost roadCost(const Edge& edge, RoutingMode mode,
                         const TrafficProfile& profile=simulationSpeeds) {
    if(!std::isfinite(edge.w) || edge.w<0 || edge.traffic<0 || edge.traffic>=4)
        throw std::invalid_argument("Invalid road distance or traffic level");
    auto minutes=[&](double speed) {
        if(!std::isfinite(speed) || speed<=0)throw std::invalid_argument("Invalid speed");
        double value=edge.w*(60.0/speed);
        if(!std::isfinite(value))throw std::overflow_error("Travel time overflow");
        return value;
    };
    double normal=minutes(profile[0]);
    double speed=profile[edge.traffic];
    double time=minutes(speed);
    if(edge.closed) {
        constexpr double inf=std::numeric_limits<double>::infinity();
        return {0,normal,inf,inf};
    }
    return {speed,normal,time,mode==RoutingMode::Time?time:edge.w};
}
