#pragma once
#include "Scene.hpp"
#include <array>
#include <string>
namespace tassili {
GLuint loadProgram(const std::filesystem::path& dir,const std::string& name);
GLuint loadTexture(const std::filesystem::path& path,bool flip,bool mipmaps);
void matrix(GLuint program,const char* name,const mat4& m);
void vector3(GLuint program,const char* name,vec3 v);
void integer(GLuint program,const char* name,int value);
struct View {
    int width=0,height=0;
    vec3 eye{};
    mat4 vp{1};
    bool shadows=true,normals=true,particles=true,hud=true;
};
class Renderer {
public:
    void init(const std::filesystem::path& root);
    void draw(const Mission& mission,const View& view);
    void clear();
private:
    GLuint surface=0,depth=0,sky=0,dust=0,shadowFBO=0,shadowTexture=0,emptyVAO=0,dustVAO=0,dustVBO=0;
    std::array<GLuint,4> textures{};
    std::array<Mesh,ShapeCount> meshes{};
    std::vector<Item> backdrop,items;
};
}
