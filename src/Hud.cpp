#include "Hud.hpp"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace tassili {
using Color=glm::vec4;
static const Color paper(.99f,.965f,.90f,1),soft(.78f,.82f,.80f,1),amber(1,.69f,.32f,1),
    turquoise(.46f,.94f,.81f,1),night(.075f,.116f,.127f,.92f);
void Hud::init(const std::filesystem::path& root){
    program=loadProgram(root/"shaders","hud");texture=loadTexture(root/"textures/barlow.png",false,false);
    std::ifstream in(root/"textures/barlow.metrics");int code,count=0;Glyph g{};
    while(in>>code>>g.x>>g.y>>g.w>>g.h>>g.left>>g.top>>g.advance){glyphs.at(code)=g;count++;}
    if(count!=224)throw std::runtime_error("Metriques de la police incompletes");
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    for(int i=0;i<3;i++)glEnableVertexAttribArray(i);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(Ink),(void*)offsetof(Ink,pos));
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Ink),(void*)offsetof(Ink,uv));
    glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Ink),(void*)offsetof(Ink,color));
}
void Hud::rect(float x,float y,float w,float h,Color c){
    vec2 a(x,y),b(x+w,y),d(x,y+h),e(x+w,y+h);
    for(auto p:{a,b,e,a,e,d})vertices.push_back({p,vec2(-1),c});
}
void Hud::line(vec2 a,vec2 b,float width,Color c){
    vec2 d=b-a;if(glm::length(d)<.001f)return;
    vec2 n=glm::normalize(vec2(-d.y,d.x))*width*.5f;
    for(auto v:{a+n,b+n,b-n,a+n,b-n,a-n})vertices.push_back({v,vec2(-1),c});
}
void Hud::text(float x,float base,float pixels,const std::wstring& str,Color c){
    const float k=pixels/48.f;
    for(wchar_t ch:str){
        const Glyph& g=glyphs[ch<256?ch:L'?'];
        vec2 a(x+g.left*k,base+g.top*k),b=a+vec2(g.w*k,0),d=a+vec2(0,g.h*k),e=b+vec2(0,g.h*k);
        vec2 t(g.x/1024.f,g.y/952.f),u((g.x+g.w)/1024.f,(g.y+g.h)/952.f);
        vertices.insert(vertices.end(),{{a,t,c},{b,{u.x,t.y},c},{e,u,c},{a,t,c},{e,u,c},{d,{t.x,u.y},c}});
        x+=g.advance*k;
    }
}
void Hud::draw(const Mission& s,const View& v,bool showHelp){
    const float scale=std::min(v.width/1210.f,v.height/670.f);
    const float w=v.width/scale,h=v.height/scale;vertices.clear();
    auto project=[&](vec3 p,vec2& out){
        glm::vec4 q=v.vp*glm::vec4(p,1);if(q.w<=0)return false;
        out={(q.x/q.w*.5f+.5f)*w,(.5f-q.y/q.w*.5f)*h};
        return out.x>20 && out.x<w-20 && out.y>88 && out.y<h-110;
    };
    // Two ground marks show the predicted grip position and the sample centre.
    if(s.phase==Phase::Ready){
        auto ring=[&](vec3 p,float r,Color color){
            for(int j=0;j<40;j++){if(j%10>=7)continue;vec2 a,b;float t=j*2*pi/40,dt=2*pi/40;
                if(project(p+vec3(std::cos(t)*r,0,std::sin(t)*r),a) &&
                   project(p+vec3(std::cos(t+dt)*r,0,std::sin(t+dt)*r),b))line(a,b,2.1f,color);}
        };
        vec3 foot=s.pickup();foot.y=.023f;
        ring(foot,.29f,s.aligned()?turquoise:paper);
        ring({s.rock.x,.021f,s.rock.z},.33f,s.aligned()?turquoise:amber);
    }
    rect(24,22,256,65,night);rect(24,22,4,65,amber);
    // Section of a sandstone ridge used as the mission emblem.
    line({40,65},{52,43},2.7f,amber);line({52,43},{63,62},2.7f,amber);
    line({53,62},{65,48},2.7f,amber);line({65,48},{74,65},2.7f,amber);
    text(87,52,29,L"Mission Tassili",paper);text(88,73,14,L"PRÉLÈVEMENT GÉOLOGIQUE",soft);
    rect(w-193,22,169,65,night);
    text(w-176,48,15,L"ÉCHANTILLON",soft);
    text(w-176,74,25,s.stored?L"1 / 1":L"0 / 1",s.stored?turquoise:paper);
    std::wstring status,detail;
    switch(s.phase){
    case Phase::Ready:
        if(s.aligned()){status=L"Prêt à saisir";detail=L"Appuyez sur E pour fermer la pince.";}
        else if(s.missed){status=L"Prise à vide";detail=L"Rapprochez le repère blanc du cercle orange.";}
        else{status=L"Alignez la pince";detail=L"Superposez le repère blanc au cercle orange.";}
        break;
    case Phase::Reach: case Phase::Closing: status=L"Prélèvement en cours";detail=L"La pince s'approche du sol.";break;
    case Phase::Miss: status=L"Prise à vide";detail=L"La pierre est restée au sol.";break;
    case Phase::Lift: status=L"Échantillon saisi";detail=L"Le bras soulève la pierre.";break;
    case Phase::Carry: status=L"Échantillon en pince";detail=L"Appuyez sur E pour le déposer dans le bac.";break;
    case Phase::Swing:case Phase::Lower:status=L"Transfert vers le bac";detail=L"Le bras pivote avec son échantillon.";break;
    case Phase::Open: case Phase::Return:status=L"Échantillon déposé";detail=L"Le bras revient en position de repos.";break;
    case Phase::Done:status=L"Collecte terminée";detail=L"Repartez avec la pierre ou rejouez avec R.";break;
    }
    const float y=h-148;
    rect(24,y,390,79,night);rect(24,y,4,79,s.attached||s.stored||s.aligned()?turquoise:amber);
    text(41,y+33,26,status,paper);text(41,y+59,17,detail,soft);
    if(s.phase==Phase::Ready){
        std::wostringstream distance;distance<<std::fixed<<std::setprecision(2)<<s.error()<<L" m";
        std::wstring value=distance.str();std::replace(value.begin(),value.end(),L'.',L',');
        rect(w-177,h-135,153,66,night);text(w-161,h-109,15,L"ÉCART DE PRISE",soft);text(w-161,h-83,25,value,s.aligned()?turquoise:paper);
    }
    if(s.demoStep>=0){rect(w*.5f-77,25,154,32,night);text(w*.5f-64,47,15,L"DÉMO AUTOMATIQUE",amber);}
    rect(0,h-49,w,49,night);
    text(24,h-19,17,L"Flèches   Piloter",paper);text(193,h-19,17,L"E   Saisir / déposer",paper);
    text(394,h-19,17,L"Glisser   Orbiter",paper);text(575,h-19,17,L"Molette   Zoom",paper);
    text(w-400,h-19,17,L"F5   Démo",amber);text(w-273,h-19,17,L"R   Rejouer",soft);text(w-137,h-19,17,L"H   Aide",soft);
    if(showHelp){
        const float x=w-338,yhelp=103;
        rect(x,yhelp,314,200,night);text(x+18,yhelp+34,23,L"Commandes de rendu",paper);
        text(x+18,yhelp+67,18,v.shadows?L"1   Ombres portées   ·   oui":L"1   Ombres portées   ·   non",soft);
        text(x+18,yhelp+96,18,v.normals?L"2   Relief des textures   ·   oui":L"2   Relief des textures   ·   non",soft);
        text(x+18,yhelp+125,18,v.particles?L"3   Poussière   ·   oui":L"3   Poussière   ·   non",soft);
        text(x+18,yhelp+154,18,L"Tab   Masquer les indications",soft);text(x+18,yhelp+183,18,L"Échap   Quitter",soft);
    }
    glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program);glUniform2f(glGetUniformLocation(program,"viewport"),w,h);integer(program,"atlas",0);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Ink),vertices.data(),GL_STREAM_DRAW);glDrawArrays(GL_TRIANGLES,0,GLsizei(vertices.size()));
    glDisable(GL_BLEND);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);
}
void Hud::clear(){glDeleteTextures(1,&texture);glDeleteProgram(program);glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
}
