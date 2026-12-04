#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "Hud.hpp"
#include <fstream>
#include <stdexcept>
#include <memory>
namespace fs=std::filesystem;
using namespace tassili;
namespace {
struct App {
    Mission mission;
    Renderer renderer;
    Hud hud;
    View view;
    float azimuth=1.17f,elevation=.245f,distance=6.05f;
    double mouseX=0,mouseY=0;
    bool dragging=false,help=false;
};
App& app(GLFWwindow* w){return *static_cast<App*>(glfwGetWindowUserPointer(w));}
void keys(GLFWwindow* w,int key,int,int action,int){
    if(action!=GLFW_PRESS)return;
    App& a=app(w);
    switch(key){
    case GLFW_KEY_ESCAPE:glfwSetWindowShouldClose(w,true);break;
    case GLFW_KEY_R:a.mission=Mission{};break;
    case GLFW_KEY_E:if(a.mission.demoStep<0)a.mission.action();break;
    case GLFW_KEY_F5:a.mission.startDemo();break;
    case GLFW_KEY_H:a.help=!a.help;break;
    case GLFW_KEY_TAB:a.view.hud=!a.view.hud;break;
    case GLFW_KEY_1:a.view.shadows=!a.view.shadows;break;
    case GLFW_KEY_2:a.view.normals=!a.view.normals;break;
    case GLFW_KEY_3:a.view.particles=!a.view.particles;break;
    }
}
void scroll(GLFWwindow* w,double,double y){auto& a=app(w);a.distance=std::clamp(a.distance*float(std::exp(-y*.10)),3.25f,12.f);}
void mouseButton(GLFWwindow* w,int button,int action,int){
    if(button!=GLFW_MOUSE_BUTTON_LEFT)return;
    auto& a=app(w);a.dragging=action==GLFW_PRESS;glfwGetCursorPos(w,&a.mouseX,&a.mouseY);
}
void cursor(GLFWwindow* w,double x,double y){
    auto& a=app(w);
    if(a.dragging){a.azimuth-=float(x-a.mouseX)*.005f;a.elevation=std::clamp(a.elevation+float(y-a.mouseY)*.005f,.10f,1.42f);}
    a.mouseX=x;a.mouseY=y;
}
void draw(GLFWwindow* w,App& a){
    glfwGetFramebufferSize(w,&a.view.width,&a.view.height);
    if(a.view.width<=0||a.view.height<=0)return;
    vec3 target=a.mission.toWorld({0,.99f,.78f});
    vec3 dir(std::sin(a.azimuth)*std::cos(a.elevation),std::sin(a.elevation),std::cos(a.azimuth)*std::cos(a.elevation));
    a.view.eye=target+dir*a.distance;
    mat4 projection=glm::perspective(glm::radians(47.f),float(a.view.width)/a.view.height,.07f,115.f);
    a.view.vp=projection*glm::lookAt(a.view.eye,target,vec3(0,1,0));
    a.renderer.draw(a.mission,a.view);if(a.view.hud)a.hud.draw(a.mission,a.view,a.help);
}
void check(bool passed,const char* message){if(!passed)throw std::runtime_error(message);}
void capture(const fs::path& file,const View& v){
    std::vector<uint8_t> image(size_t(v.width)*v.height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glReadPixels(0,0,v.width,v.height,GL_RGB,GL_UNSIGNED_BYTE,image.data());
    std::ofstream out(file,std::ios::binary);out<<"P6\n"<<v.width<<" "<<v.height<<"\n255\n";
    for(int y=v.height-1;y>=0;y--)out.write(reinterpret_cast<char*>(image.data()+size_t(y)*v.width*3),v.width*3);
    check(bool(out),"Echec d'ecriture de la capture");
}
void verify(GLFWwindow* w,App& a,const fs::path& path){
    fs::create_directories(path);std::ofstream log(path/"verification.txt");
    log<<"OpenGL : "<<glGetString(GL_VERSION)<<"\nGPU : "<<glGetString(GL_RENDERER)<<"\n";
    auto snap=[&](const char* name){draw(w,a);capture(path/(std::string(name)+".ppm"),a.view);check(glGetError()==GL_NO_ERROR,"Erreur de rendu OpenGL");};
    auto seconds=[&](float duration,float throttle=0,float steer=0){
        for(int i=0;i<int(std::round(duration*120));i++)a.mission.update(1.f/120.f,throttle,steer);
    };
    Mission& s=a.mission;snap("01-approche");
    vec3 original=s.rock;s.action();seconds(2.5f);
    check(s.phase==Phase::Ready && s.missed && glm::distance(s.rock,original)<.0001f,"La prise a vide a deplace la pierre");
    log<<"OK : prise a vide, pierre immobile.\n";
    seconds(1.10f,1);check(s.aligned(),"Alignement du prelevement");snap("02-aligne");
    s.action();seconds(2.5f);check(s.attached && s.phase==Phase::Carry && s.rock.y>1.4f,"Echec de la saisie");
    vec3 relative=vec3(glm::inverse(s.base())*glm::vec4(s.rock,1));
    seconds(.70f,.8f,.7f);
    check(glm::length(vec3(glm::inverse(s.base())*glm::vec4(s.rock,1))-relative)<.001f,"La prise glisse en mouvement");
    check(!s.dust.empty(),"Poussiere absente en mouvement");snap("03-saisie");log<<"OK : saisie, transport, virage et poussiere.\n";
    s.action();seconds(2.05f);snap("04-transfert");seconds(3.0f);
    check(s.stored && !s.attached && s.phase==Phase::Done,"Depot incomplet");
    vec3 where=vec3(glm::inverse(s.base())*glm::vec4(s.rock,1));
    check(std::abs(where.x)<.11f && std::abs(where.z+.69f)<.15f && std::abs(where.y-1.045f)<.02f,"Pierre hors du bac");
    seconds(.5f,1,-1);check(glm::length(vec3(glm::inverse(s.base())*glm::vec4(s.rock,1))-where)<.001f,"Pierre instable dans le bac");
    snap("05-collecte");log<<"OK : position et transport dans le bac.\n";
    s.startDemo();seconds(22.f);check(s.stored && s.phase==Phase::Done && s.demoStep==-1,"Demo automatique incomplete");
    s=Mission{};check(!s.stored && !s.attached && !s.missed && s.dust.empty(),"Reinitialisation incomplete");
    a.view.shadows=false;a.view.normals=false;a.view.particles=false;a.help=true;snap("06-options");
    log<<"OK : demonstration, reinitialisation, options de rendu, lecture du framebuffer.\n";
}
fs::path resourceRoot(){
    std::wstring name(32768,L'\0');DWORD n=GetModuleFileNameW(nullptr,name.data(),DWORD(name.size()));
    if(!n||n>=name.size())throw std::runtime_error("Chemin de l'executable inaccessible");name.resize(n);
    fs::path dir=fs::path(name).parent_path();
    for(int i=0;i<6;i++){if(fs::exists(dir/"shaders/surface.vert") && fs::exists(dir/"models/chassis.obj"))return dir;dir=dir.parent_path();}
    throw std::runtime_error("Ressources introuvables. Extrayez tout le ZIP avant de lancer MissionTassili.exe.");
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    int argc=0; LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    bool testing=argc==3 && std::wstring(argv[1])==L"--verifier";
    fs::path output=testing?fs::path(argv[2]):fs::path();
    if(argv)LocalFree(argv);
    try{
        auto root=resourceRoot();
        if(!glfwInit())throw std::runtime_error("GLFW ne peut pas ouvrir une session graphique.");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
        glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_SAMPLES,4);
        if(testing)glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
        GLFWwindow* w=glfwCreateWindow(1280,760,"Mission Tassili | Exploration geologique",nullptr,nullptr);
        if(!w){const char* reason=nullptr;glfwGetError(&reason);throw std::runtime_error(std::string("OpenGL 3.3 Core requis. ")+(reason?reason:""));}
        glfwSetWindowSizeLimits(w,720,480,GLFW_DONT_CARE,GLFW_DONT_CARE);
        glfwMakeContextCurrent(w);glfwSwapInterval(testing?0:1);
        if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))throw std::runtime_error("Chargement OpenGL impossible.");
        App a;glfwSetWindowUserPointer(w,&a);glfwSetKeyCallback(w,keys);glfwSetScrollCallback(w,scroll);
        glfwSetMouseButtonCallback(w,mouseButton);glfwSetCursorPosCallback(w,cursor);
        a.renderer.init(root);a.hud.init(root);
        if(testing)verify(w,a,output);
        else{
            double prior=glfwGetTime(),accumulator=0;constexpr double step=1./120.;
            while(!glfwWindowShouldClose(w)){
                glfwPollEvents();
                int width,height;glfwGetFramebufferSize(w,&width,&height);
                if(width<=0||height<=0){glfwWaitEventsTimeout(.15);prior=glfwGetTime();continue;}
                double now=glfwGetTime();accumulator+=std::min(now-prior,.12);prior=now;
                auto down=[&](int k){return glfwGetKey(w,k)==GLFW_PRESS;};
                float throttle=float(down(GLFW_KEY_UP)||down(GLFW_KEY_W)||down(GLFW_KEY_Z))-float(down(GLFW_KEY_DOWN)||down(GLFW_KEY_S));
                float steer=float(down(GLFW_KEY_LEFT)||down(GLFW_KEY_A)||down(GLFW_KEY_Q))-float(down(GLFW_KEY_RIGHT)||down(GLFW_KEY_D));
                while(accumulator>=step){a.mission.update(float(step),throttle,steer);accumulator-=step;}
                draw(w,a);glfwSwapBuffers(w);
            }
        }
        a.hud.clear();a.renderer.clear();glfwDestroyWindow(w);glfwTerminate();return 0;
    }catch(const std::exception& e){
        if(testing){fs::create_directories(output);std::ofstream(output/"erreur.txt")<<e.what()<<"\n";}
        else MessageBoxA(nullptr,e.what(),"Mission Tassili",MB_OK|MB_ICONERROR);
        glfwTerminate();return 1;
    }
}
