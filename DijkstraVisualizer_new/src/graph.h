#pragma once

#include <string>
#include <utility>
#include <vector>

struct GeoPoint {
    double lat;
    double lon;
};

struct Node {
    int id;
    int x;
    int y;
    double lat = 0;
    double lon = 0;
};

using Vertex = Node;

struct Edge {
    int u;
    int v;
    double w;
    int traffic = 1;   // 0 = low, 1 = medium, 2 = high (illustrative)
};

struct Graph {
    std::vector<Node> nodes;
    std::vector<Edge> edges;
};

struct State {
    std::vector<double> d;
    std::vector<int> parent;
    std::vector<bool> done;
    std::vector<std::pair<double,int>> heap;
    int current = -1;
    std::string message;
};

struct MapPreset {
    Graph graph;
    std::vector<std::string> names;
    double centerLat;
    double centerLon;
    int zoom;
};
