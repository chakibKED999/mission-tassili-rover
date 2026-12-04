#pragma once
#include "Graphics.hpp"
namespace tassili {
class Hud {
public:
    void init(const std::filesystem::path& root);
    void draw(const Mission& s,const View& v,bool showHelp);
    void clear();
private:
    using Color=glm::vec4;
    struct Glyph {float x,y,w,h,left,top,advance;};
    struct Ink {vec2 pos,uv;Color color;};
    std::array<Glyph,256> glyphs{};
    std::vector<Ink> vertices;
    GLuint program=0,texture=0,vao=0,vbo=0;
    void rect(float x,float y,float w,float h,Color c);
    void line(vec2 a,vec2 b,float width,Color c);
    void text(float x,float baseline,float pixels,const std::wstring& str,Color c);
};
}
