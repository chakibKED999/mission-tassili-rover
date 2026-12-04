#include "Graphics.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include <stb_image.h>
namespace tassili {
namespace fs=std::filesystem;
static GLuint compileShader(const fs::path& file,GLenum type) {
    std::ifstream input(file); if(!input) throw std::runtime_error("Shader introuvable : "+file.string());
    std::ostringstream src; src<<input.rdbuf(); std::string code=src.str(); const char* ptr=code.c_str();
    GLuint shader=glCreateShader(type); glShaderSource(shader,1,&ptr,nullptr); glCompileShader(shader);
    GLint ok; glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if(!ok){ char log[4096]{}; glGetShaderInfoLog(shader,sizeof(log),nullptr,log); throw std::runtime_error(file.string()+"\n"+log); }
    return shader;
}
GLuint loadProgram(const fs::path& dir,const std::string& name) {
    GLuint v=compileShader(dir/(name+".vert"),GL_VERTEX_SHADER),f=compileShader(dir/(name+".frag"),GL_FRAGMENT_SHADER);
    GLuint p=glCreateProgram(); glAttachShader(p,v); glAttachShader(p,f); glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    GLint ok; glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){char log[4096]{};glGetProgramInfoLog(p,sizeof(log),nullptr,log);throw std::runtime_error(name+"\n"+log);}
    return p;
}
GLuint loadTexture(const fs::path& file,bool flip,bool mipmaps) {
    // Read through filesystem::path so the project can be extracted under an accented user name.
    std::ifstream in(file,std::ios::binary);
    if(!in) throw std::runtime_error("Texture introuvable : "+file.string());
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)),{});
    stbi_set_flip_vertically_on_load(flip); int w,h,channels;
    auto* pixels=stbi_load_from_memory(bytes.data(),static_cast<int>(bytes.size()),&w,&h,&channels,4);
    if(!pixels) throw std::runtime_error("Texture illisible : "+file.string());
    GLuint tex;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);stbi_image_free(pixels);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mipmaps?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,mipmaps?GL_REPEAT:GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,mipmaps?GL_REPEAT:GL_CLAMP_TO_EDGE);
    if(mipmaps)glGenerateMipmap(GL_TEXTURE_2D);
    return tex;
}
void matrix(GLuint p,const char* name,const mat4& m){glUniformMatrix4fv(glGetUniformLocation(p,name),1,GL_FALSE,glm::value_ptr(m));}
void vector3(GLuint p,const char* name,vec3 v){glUniform3fv(glGetUniformLocation(p,name),1,glm::value_ptr(v));}
void integer(GLuint p,const char* name,int v){glUniform1i(glGetUniformLocation(p,name),v);}
static constexpr int shadowRes=2048;
void Renderer::init(const fs::path& root) {
    auto shaders=root/"shaders", tex=root/"textures";
    surface=loadProgram(shaders,"surface");depth=loadProgram(shaders,"depth");
    sky=loadProgram(shaders,"sky");dust=loadProgram(shaders,"dust");
    meshes[Box]=upload(boxGeometry()); meshes[Cylinder]=upload(cylinderGeometry());
    meshes[Ground]=upload(groundGeometry());
    meshes[Chassis]=upload(readOBJ(root/"models/chassis.obj"));meshes[Rock]=upload(readOBJ(root/"models/echantillon.obj"));
    for(int i=0;i<3;i++) meshes[MesaA+i]=upload(mesaGeometry(22+13*i));
    textures={loadTexture(tex/"sol.jpg",true,true),loadTexture(tex/"sol_normales.jpg",true,true),
              loadTexture(tex/"roche.jpg",true,true),loadTexture(tex/"roche_normales.jpg",true,true)};
    glGenVertexArrays(1,&emptyVAO); glGenVertexArrays(1,&dustVAO);glBindVertexArray(dustVAO);
    glGenBuffers(1,&dustVBO);glBindBuffer(GL_ARRAY_BUFFER,dustVBO);
    for(GLuint i=0;i<3;i++)glEnableVertexAttribArray(i);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,5*sizeof(float),nullptr);
    glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(3*sizeof(float)));
    glVertexAttribPointer(2,1,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(4*sizeof(float)));
    glGenTextures(1,&shadowTexture);glBindTexture(GL_TEXTURE_2D,shadowTexture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,shadowRes,shadowRes,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_BORDER);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_BORDER);
    const float border[]={1,1,1,1};glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,border);
    glGenFramebuffers(1,&shadowFBO);glBindFramebuffer(GL_FRAMEBUFFER,shadowFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,shadowTexture,0);
    glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Framebuffer des ombres incomplet");
    glBindFramebuffer(GL_FRAMEBUFFER,0);glEnable(GL_PROGRAM_POINT_SIZE);glEnable(GL_MULTISAMPLE);
    backdrop=landscape();
}
void Renderer::draw(const Mission& mission,const View& view) {
    const vec3 sun=glm::normalize(vec3(-.55f,.69f,.53f));
    const vec3 center(mission.position.x,.30f,mission.position.y);
    const mat4 lightVP=glm::ortho(-11.f,11.f,-11.f,11.f,.2f,48.f)*glm::lookAt(center+sun*23.f,center,vec3(0,1,0));
    items=backdrop;appendRover(items,mission);
    auto drawMesh=[&](Shape shape){ const auto& m=meshes[shape];glBindVertexArray(m.vao);glDrawElements(GL_TRIANGLES,m.count,GL_UNSIGNED_INT,nullptr); };
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    if(view.shadows) {
        glBindFramebuffer(GL_FRAMEBUFFER,shadowFBO);glViewport(0,0,shadowRes,shadowRes);glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(depth);matrix(depth,"lightProjection",lightVP);
        for(const auto& item:items)if(item.casts){matrix(depth,"model",item.model);drawMesh(item.shape);}
    }
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,view.width,view.height);glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    glUseProgram(sky);matrix(sky,"inverseViewProjection",glm::inverse(view.vp));vector3(sky,"eye",view.eye);vector3(sky,"sun",sun);
    glBindVertexArray(emptyVAO);glDrawArrays(GL_TRIANGLES,0,3);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glUseProgram(surface);
    matrix(surface,"viewProjection",view.vp);matrix(surface,"lightProjection",lightVP);
    vector3(surface,"eye",view.eye);vector3(surface,"sun",sun);integer(surface,"shadowsOn",view.shadows);
    integer(surface,"normalsOn",view.normals);integer(surface,"albedo",0);integer(surface,"normalMap",1);integer(surface,"shadowMap",2);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,shadowTexture);
    int bound=-1;
    auto modelLoc=glGetUniformLocation(surface,"model"),normalLoc=glGetUniformLocation(surface,"normalMatrix");
    auto tintLoc=glGetUniformLocation(surface,"tint"),matLoc=glGetUniformLocation(surface,"material");
    for(const auto& item:items) {
        if(item.material==Sand || item.material==Stone) {
            const int slot=item.material==Sand?0:2;
            if(bound!=slot){glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,textures[slot]);
                glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,textures[slot+1]);bound=slot;}
        }
        glUniformMatrix4fv(modelLoc,1,GL_FALSE,glm::value_ptr(item.model));
        glm::mat3 normal=glm::transpose(glm::inverse(glm::mat3(item.model)));
        glUniformMatrix3fv(normalLoc,1,GL_FALSE,glm::value_ptr(normal));
        glUniform3fv(tintLoc,1,glm::value_ptr(item.tint));glUniform1i(matLoc,item.material);drawMesh(item.shape);
    }
    if(view.particles && !mission.dust.empty()) {
        struct Point {float x,y,z,age,size;};std::vector<Point> points;
        for(auto& d:mission.dust)points.push_back({d.position.x,d.position.y,d.position.z,d.age/d.life,d.size});
        glUseProgram(dust);matrix(dust,"viewProjection",view.vp);
        glUniform1f(glGetUniformLocation(dust,"viewportScale"),view.height*.98f);
        glBindVertexArray(dustVAO);glBindBuffer(GL_ARRAY_BUFFER,dustVBO);glBufferData(GL_ARRAY_BUFFER,points.size()*sizeof(Point),points.data(),GL_STREAM_DRAW);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
        glDrawArrays(GL_POINTS,0,GLsizei(points.size()));glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    }
    glActiveTexture(GL_TEXTURE0);
}
void Renderer::clear() {
    for(auto& m:meshes)release(m);
    glDeleteTextures(4,textures.data());glDeleteTextures(1,&shadowTexture);glDeleteFramebuffers(1,&shadowFBO);
    glDeleteVertexArrays(1,&dustVAO);glDeleteVertexArrays(1,&emptyVAO);glDeleteBuffers(1,&dustVBO);
    for(GLuint p:{surface,depth,sky,dust})glDeleteProgram(p);
}
}
