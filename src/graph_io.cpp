#include "graph_io.h"
#include "traffic.h"
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <set>

namespace {
constexpr double PI=3.14159265358979323846;
static std::string trim(const std::string& value) {
    size_t first=value.find_first_not_of(" \t\r\n");
    if(first==std::string::npos)return "";
    size_t last=value.find_last_not_of(" \t\r\n");
    return value.substr(first,last-first+1);
}

static bool parseCsvRow(const std::string& line,std::vector<std::string>& fields) {
    fields.clear();
    std::string field;
    bool quoted=false,quoteClosed=false;
    for(size_t i=0;i<line.size();++i) {
        char ch=line[i];
        if(quoted) {
            if(ch=='"') {
                if(i+1<line.size()&&line[i+1]=='"') { field+='"'; ++i; }
                else { quoted=false; quoteClosed=true; }
            } else field+=ch;
        } else if(ch==',') {
            fields.push_back(trim(field)); field.clear(); quoteClosed=false;
        } else if(ch=='"'&&!quoteClosed&&trim(field).empty()) {
            field.clear(); quoted=true;
        } else if(quoteClosed&&!std::isspace((unsigned char)ch)) {
            return false;
        } else field+=ch;
    }
    if(quoted)return false;
    fields.push_back(trim(field));
    return true;
}

static bool parseInteger(const std::string& value,int& result) {
    std::istringstream input(value);
    input>>result;
    if(!input)return false;
    input>>std::ws;
    return input.eof();
}

static bool isCsvHeader(const std::vector<std::string>& fields) {
    if(fields.size()!=3)return false;
    auto lower=[](std::string value) {
        for(char& ch:value)ch=(char)std::tolower((unsigned char)ch);
        return value;
    };
    std::string from=lower(fields[0]),to=lower(fields[1]),weight=lower(fields[2]);
    bool validFrom=from=="from"||from=="source"||from=="u";
    bool validTo=to=="to"||to=="target"||to=="v";
    return validFrom&&validTo&&(weight=="weight"||weight=="cost");
}


void validateRoad(const Edge& e) {
    // Every later edit must remain representable, even on a 199-hop route.
    for(int level=0;level<4;++level) {
        Edge candidate{e.u,e.v,e.w,level};
        if(roadCost(candidate,RoutingMode::Time).weight>std::numeric_limits<double>::max()/200)
            throw std::invalid_argument("Road too long for simulation.");
    }
    roadCost(e,RoutingMode::Distance);
}
}

GraphFile readGraph(std::istream& f,bool csv) {
    GraphFile file;
    if(csv) {
        std::vector<Edge> ne;
        std::vector<std::string> fields;
        std::string line;
        int maxId=-1,lineNumber=0;
        bool sawData=false;
        while(std::getline(f,line)) {
            ++lineNumber;
            std::string bad="Invalid CSV data on line "+std::to_string(lineNumber)+".";
            if(lineNumber==1&&line.rfind("\xEF\xBB\xBF",0)==0)line.erase(0,3);
            std::string row=trim(line);
            if(row.empty()||row[0]=='#')continue;
            if(!parseCsvRow(row,fields)) { throw std::invalid_argument(bad); }
            if(!sawData&&isCsvHeader(fields)) { sawData=true; continue; }
            int u,v; double w; size_t used=0;
            if(fields.size()!=3||!parseInteger(fields[0],u)||!parseInteger(fields[1],v)) {
                throw std::invalid_argument(bad);
            }
            try { w=std::stod(fields[2],&used); }
            catch(const std::exception&) { throw std::invalid_argument(bad); }
            if(used!=fields[2].size()||u<0||v<0||u>=200||v>=200||u==v||w<0||
               !std::isfinite(w)||ne.size()>=2000) { throw std::invalid_argument(bad); }
            for(const auto& e:ne)
                if((e.u==u&&e.v==v)||(e.u==v&&e.v==u)) { throw std::invalid_argument("Duplicate road. "+bad); }
            maxId=std::max(maxId,std::max(u,v));
            ne.push_back({u,v,w});
            validateRoad(ne.back());
            sawData=true;
        }
        if(ne.empty()) { throw std::invalid_argument("CSV file contains no roads."); }
        std::vector<Vertex> nv;
        int n=maxId+1;
        for(int i=0;i<n;++i) {
            double angle=-PI/2+2*PI*i/n;
            nv.push_back({i,(int)std::lround(525+300*std::cos(angle)),
                            (int)std::lround(450+300*std::sin(angle))});
        }
        file.graph={std::move(nv),std::move(ne)};
        file.source=0;
        file.target=n-1;
        return file;
    }
    int n,m,s,t;
    if(!(f>>n)||n<0||n>200) { throw std::invalid_argument("Invalid graph file."); }
    std::vector<Vertex> nv;
    for(int i=0;i<n;++i) {
        int x,y;
        if(!(f>>x>>y)) { throw std::invalid_argument("Invalid vertex data."); }
        nv.push_back({i,x,y});
    }
    if(!(f>>m)||m<0||m>2000) { throw std::invalid_argument("Invalid edge count."); }
    std::vector<Edge> ne;
    for(int i=0;i<m;++i) {
        int u,v; double w;
        if(!(f>>u>>v>>w)||u<0||v<0||u>=n||v>=n||u==v||w<0||!std::isfinite(w)) {
            throw std::invalid_argument("Invalid edge data.");
        }
        ne.push_back({u,v,w});
    }
    if(!(f>>s>>t)||s<-1||s>=n||t<-1||t>=n) { throw std::invalid_argument("Invalid source/target."); }
    file.source=s;
    file.target=t;
    std::string tag;
    if(f>>tag) {
        file.legacy=tag=="GEO";
        file.geographic=file.legacy || tag=="GEO2";
        if(!file.geographic && tag!="XY2")throw std::invalid_argument("Unknown graph version.");
        if(file.geographic)for(auto& v:nv) {
            std::string name;
            if(!(f>>v.lat>>v.lon) || !std::isfinite(v.lat) || !std::isfinite(v.lon) ||
               std::abs(v.lat)>90 || std::abs(v.lon)>180)
                throw std::invalid_argument("Invalid map position.");
            std::getline(f,name);
            file.names.push_back(trim(name));
        }
        for(auto& e:ne) {
            if(!(f>>e.traffic))throw std::invalid_argument("Missing traffic level.");
            if(file.legacy)e.traffic=legacyTraffic(e.traffic);
            else if(!(f>>e.closed))throw std::invalid_argument("Invalid closure flag.");
        }
        if(f>>tag)throw std::invalid_argument("Unexpected graph data.");
    }
    std::set<std::pair<int,int>> seen;
    for(const auto& e:ne) {
        if(!seen.insert(std::minmax(e.u,e.v)).second)throw std::invalid_argument("Duplicate road.");
        validateRoad(e);
    }
    file.graph={std::move(nv),std::move(ne)};
    return file;
}

void writeGraph(std::ostream& out,const Graph& graph,int source,int target,
                bool geographic,const std::vector<std::string>& names) {
    out<<std::setprecision(17)<<graph.nodes.size()<<'\n';
    for(const auto& v:graph.nodes)out<<v.x<<' '<<v.y<<'\n';
    out<<graph.edges.size()<<'\n';
    for(const auto& e:graph.edges)out<<e.u<<' '<<e.v<<' '<<e.w<<'\n';
    out<<source<<' '<<target<<'\n'<<(geographic?"GEO2":"XY2")<<'\n';
    if(geographic)for(const auto& v:graph.nodes)
        out<<v.lat<<' '<<v.lon<<' '<<names.at(v.id)<<'\n';
    for(const auto& e:graph.edges)out<<e.traffic<<' '<<int(e.closed)<<'\n';
    if(!out)throw std::runtime_error("Graph write failed.");
}
