#pragma once
#include "graph.h"
#include <iosfwd>

struct GraphFile {
    Graph graph;
    std::vector<std::string> names;
    int source=-1, target=-1;
    bool geographic=false;
    bool legacy=false;
};

// Parse into a temporary value. A failed import leaves the open graph intact.
GraphFile readGraph(std::istream& input,bool csv);
void writeGraph(std::ostream& output,const Graph& graph,int source,int target,
                bool geographic,const std::vector<std::string>& names);
