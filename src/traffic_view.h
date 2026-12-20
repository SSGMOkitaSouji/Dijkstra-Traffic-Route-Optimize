#pragma once
#include "traffic.h"

inline constexpr unsigned trafficColors[]{0x24BD72,0xF5D92F,0xFF882D,0xF34650};
inline constexpr unsigned closedColor=0x505865, routeColor=0x8554FF;

struct RoadView {
    RoadCost cost;
    unsigned color;
    const char* label;
};

inline RoadView describeRoad(const Edge& e,RoutingMode mode) {
    auto cost=roadCost(e,mode);
    return {cost,e.closed?closedColor:trafficColors[e.traffic],
            e.closed?"Closed":levelNames[e.traffic]};
}
