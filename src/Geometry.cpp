#include "Geometry.hpp"
#include <array>
#include <fstream>
#include <sstream>
#include <map>
#include <stdexcept>
namespace tassili {
Mesh upload(const Geometry& g) {
    Mesh m; m.count=static_cast<GLsizei>(g.indices.size());
    glGenVertexArrays(1,&m.vao); glBindVertexArray(m.vao);
    glGenBuffers(1,&m.vbo); glBindBuffer(GL_ARRAY_BUFFER,m.vbo);
    glBufferData(GL_ARRAY_BUFFER,g.vertices.size()*sizeof(Vertex),g.vertices.data(),GL_STATIC_DRAW);
    glGenBuffers(1,&m.ebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,g.indices.size()*sizeof(uint32_t),g.indices.data(),GL_STATIC_DRAW);
    for(GLuint i=0;i<3;i++) glEnableVertexAttribArray(i);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,position));
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,normal));
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,uv));
    glBindVertexArray(0); return m;
}
void release(Mesh& m) {glDeleteBuffers(1,&m.ebo); glDeleteBuffers(1,&m.vbo); glDeleteVertexArrays(1,&m.vao); m={};}
Geometry readOBJ(const std::filesystem::path& path) {
    std::ifstream input(path); if(!input) throw std::runtime_error("Modele introuvable : "+path.string());
    std::vector<vec3> pos,norm; std::vector<vec2> uv;
    std::map<std::array<int,3>,uint32_t> unique;
    Geometry g; std::string line,kind;
    while(std::getline(input,line)) {
        std::istringstream row(line); kind.clear(); row>>kind;
        if(kind=="v" || kind=="vn") { vec3 v; row>>v.x>>v.y>>v.z; (kind=="v"?pos:norm).push_back(v); }
        else if(kind=="vt") {vec2 t; row>>t.x>>t.y; uv.push_back(t);}
        else if(kind=="f") {
            std::vector<uint32_t> face; std::string token;
            while(row>>token) {
                std::replace(token.begin(),token.end(),'/',' '); std::istringstream triple(token);
                std::array<int,3> k{}; if(!(triple>>k[0]>>k[1]>>k[2])) throw std::runtime_error("Face OBJ sans normale ou UV");
                auto [it,added]=unique.emplace(k,static_cast<uint32_t>(g.vertices.size()));
                if(added) g.vertices.push_back({pos.at(k[0]-1),norm.at(k[2]-1),uv.at(k[1]-1)});
                face.push_back(it->second);
            }
            for(size_t i=2;i<face.size();++i) g.indices.insert(g.indices.end(),{face[0],face[i-1],face[i]});
        }
    }
    if(g.indices.empty()) throw std::runtime_error("Modele vide : "+path.string());
    return g;
}
static void quad(Geometry& g,vec3 a,vec3 b,vec3 c,vec3 d) {
    const auto k=static_cast<uint32_t>(g.vertices.size()); vec3 n=glm::normalize(glm::cross(b-a,c-a));
    g.vertices.insert(g.vertices.end(),{{a,n,{0,0}},{b,n,{1,0}},{c,n,{1,1}},{d,n,{0,1}}});
    g.indices.insert(g.indices.end(),{k,k+1,k+2,k,k+2,k+3});
}
Geometry boxGeometry() {
    Geometry g; const float s=.5f;
    for(int axis=0;axis<3;++axis) for(float sign:{-1.f,1.f}) {
        vec3 n(0),u(0),v(0); n[axis]=s*sign; u[(axis+1)%3]=s; v[(axis+2)%3]=s*sign;
        quad(g,n-u-v,n+u-v,n+u+v,n-u+v);
    } return g;
}
Geometry cylinderGeometry() {
    Geometry g; constexpr int sides=32;
    for(int i=0;i<=sides;i++) {
        float angle=2*pi*i/sides; vec3 n(std::cos(angle),0,std::sin(angle));
        g.vertices.push_back({n*.5f+vec3(0,-.5f,0),n,{float(i)/sides,0}});
        g.vertices.push_back({n*.5f+vec3(0,.5f,0),n,{float(i)/sides,1}});
        if(i<sides) {uint32_t k=i*2;g.indices.insert(g.indices.end(),{k,k+1,k+2,k+2,k+1,k+3});}
    }
    for(float side:{-1.f,1.f}) {
        uint32_t center=static_cast<uint32_t>(g.vertices.size()); vec3 n(0,side,0);
        g.vertices.push_back({n*.5f,n,{.5f,.5f}});
        for(int i=0;i<=sides;i++) {
            float angle=-side*2*pi*i/sides;
            vec2 p(.5f*std::cos(angle),.5f*std::sin(angle));
            g.vertices.push_back({{p.x,side*.5f,p.y},n,p+vec2(.5f)});
            if(i) g.indices.insert(g.indices.end(),{center,center+uint32_t(i),center+uint32_t(i+1)});
        }
    } return g;
}
float terrainHeight(float x,float z) {
    float a=glm::smoothstep(7.7f,22.f,std::hypot(x,z));
    return a*(.55f*std::sin(x*.33f+z*.22f)+.76f*std::sin(z*.24f-x*.13f)+.3f*std::cos(z*.51f+x*.22f));
}
Geometry groundGeometry() {
    Geometry g; constexpr int cells=110; constexpr float step=1.08f;
    for(int iz=0;iz<=cells;iz++) for(int ix=0;ix<=cells;ix++) {
        float x=(ix-cells/2)*step,z=(iz-cells/2)*step;
        vec3 n=glm::normalize(vec3(terrainHeight(x-.1f,z)-terrainHeight(x+.1f,z),.2f,terrainHeight(x,z-.1f)-terrainHeight(x,z+.1f)));
        g.vertices.push_back({{x,terrainHeight(x,z)-.002f,z},n,{x*.48f,-z*.48f}});
        if(ix<cells && iz<cells) {
            uint32_t i=iz*(cells+1)+ix, j=i+cells+1;
            g.indices.insert(g.indices.end(),{i,j,i+1,i+1,j,j+1});
        }
    } return g;
}
Geometry mesaGeometry(int seed) {
    // Eroded sandstone towers. Shared angles give coherent horizontal strata.
    Geometry g; constexpr int sides=22;
    const std::array<vec2,8> levels={vec2(0,1.12f),{.14f,.93f},{.28f,.79f},{.51f,.72f},{.57f,.79f},{.84f,.72f},{.94f,.65f},{1.f,.50f}};
    std::array<vec3,sides> last{},now{};
    for(auto level:levels) {
        for(int i=0;i<sides;i++) {
            const float a=2*pi*i/sides;
            const float ripple=1+.15f*std::sin(3*a+seed)+.10f*std::sin(7*a-seed)+.07f*std::cos(4*a+.7f*seed);
            const float r=level.y*ripple+.035f*std::cos(a*5+level.x*13+seed);
            now[i]={r*std::cos(a)+level.x*.09f,level.x*(1+.06f*std::sin(a*3+seed)),r*std::sin(a)};
        }
        if(level.x>0) for(int i=0;i<sides;i++) { int j=(i+1)%sides; quad(g,last[j],last[i],now[i],now[j]); }
        last=now;
    }
    for(int i=1;i<sides-1;i++) {
        uint32_t k=uint32_t(g.vertices.size());
        for(int j:{0,i+1,i}) g.vertices.push_back({now[j],{0,1,0},{0,0}});
        g.indices.insert(g.indices.end(),{k,k+1,k+2});
    }
    return g;
}
}
