// Apocaliptic Kittens — visual prototype, no game engine.
// FONTE: Estrutura base OpenGL 3.3 Core e bibliotecas (GLFW, GLAD, GLM, tinyobjloader, stb_image)
// reutilizadas do repositorio base da disciplina INF01047 (INF/UFRGS):
// https://github.com/cgvis-inf-ufrgs/cgvis-base-trabalho-final
// FONTE: Assets (texturas Poly Haven CC0 e malhas .obj) documentados em data/FONTES.txt.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <tiny_obj_loader.h>
#include <stb_image.h>
#include "cg_math.h"
#include "collisions.h"
#include "overlay.h"
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {
constexpr float PI = 3.14159265358979323846f;
constexpr int WIDTH = 1280, HEIGHT = 720;
float clamp(float v, float lo, float hi) { return std::max(lo, std::min(v, hi)); }

struct Vertex { glm::vec3 p, n; glm::vec2 uv; };
struct ObjStats { size_t triangles=0, authoredNormals=0, authoredUVs=0; };
// Reads a triangulated OBJ into a flat vertex list (no OpenGL, so --self-test can check it).
// Normals: the authored vn of each corner when the file has them (smooth shading where the
// artist made it smooth); otherwise the face normal (flat shading). An authored normal that
// points against the face winding is kept, since it reflects the intended shading.
// UVs: the authored vt when present; otherwise a planar projection on the dominant axis of the
// face normal, in object units, so the texture keeps its proportions.
bool loadObjVertices(const std::string& file, std::vector<Vertex>& data, ObjStats* stats=nullptr) {
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warning, error;
    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warning, &error, file.c_str(), "data/", true)) {
        std::cerr << "OBJ nao encontrado: " << file << " " << error << '\n'; return false;
    }
    ObjStats st;
    data.clear();
    for (const auto& shape : shapes) {
        size_t off=0;
        for (int faceCount : shape.mesh.num_face_vertices) {
            if (faceCount != 3) { off += faceCount; continue; }
            glm::vec3 p[3];
            for (int k=0;k<3;k++) {
                int id=shape.mesh.indices[off+k].vertex_index;
                if (id<0 || 3*id+2 >= static_cast<int>(attrib.vertices.size())) return false;
                p[k] = glm::vec3(attrib.vertices[3*id], attrib.vertices[3*id+1], attrib.vertices[3*id+2]);
            }
            glm::vec3 faceNormal = glm::cross(p[1]-p[0],p[2]-p[0]);
            if (glm::length(faceNormal)<0.00001f) { off+=3; continue; }
            faceNormal=glm::normalize(faceNormal);
            st.triangles++;
            for (int k=0;k<3;k++) {
                const auto& idx=shape.mesh.indices[off+k];
                glm::vec3 n=faceNormal;
                if (idx.normal_index>=0 && static_cast<size_t>(3*idx.normal_index+2)<attrib.normals.size()) {
                    glm::vec3 vn(attrib.normals[3*idx.normal_index],attrib.normals[3*idx.normal_index+1],
                                 attrib.normals[3*idx.normal_index+2]);
                    if (glm::length(vn)>0.00001f) { n=glm::normalize(vn); st.authoredNormals++; }
                }
                glm::vec2 uv;
                if (idx.texcoord_index>=0 && static_cast<size_t>(2*idx.texcoord_index+1)<attrib.texcoords.size()) {
                    uv={attrib.texcoords[2*idx.texcoord_index],attrib.texcoords[2*idx.texcoord_index+1]};
                    st.authoredUVs++;
                } else if (std::abs(faceNormal.y)>.6f) uv={p[k].x+.5f,p[k].z+.5f};
                else if (std::abs(faceNormal.z)>.6f) uv={p[k].x+.5f,p[k].y+.5f};
                else uv={p[k].z+.5f,p[k].y+.5f};
                data.push_back({p[k],n,uv});
            }
            off+=3;
        }
    }
    if (stats) *stats=st;
    return !data.empty();
}
struct Mesh {
    GLuint vao=0, vbo=0; GLsizei count=0;
    bool load(const std::string& file) {
        std::vector<Vertex> data;
        if (!loadObjVertices(file, data)) return false;
        count=static_cast<GLsizei>(data.size());
        glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,data.size()*sizeof(Vertex),data.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,p));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,n));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,uv));
        glBindVertexArray(0);
        return true;
    }
    void draw() const { glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,count);glBindVertexArray(0); }
    void destroy() { if(vbo)glDeleteBuffers(1,&vbo);if(vao)glDeleteVertexArrays(1,&vao); }
};

// Os caminhos de assets sao relativos a raiz do jogo (a pasta com data/ e src/preview_*.glsl).
// Na inicializacao, o jogo entra nessa pasta, procurando-a no diretorio atual, na pasta do
// executavel e dois niveis acima de cada um (bin/Debug -> raiz do repositorio). Assim ele roda
// a partir do repositorio, do pacote portatil (exe ao lado de data/) ou por duplo clique.
bool ehRaizDoJogo(const std::filesystem::path& p){
    std::error_code ec;
    return std::filesystem::exists(p/"data"/"cube.obj",ec)&&std::filesystem::exists(p/"src"/"preview_vertex.glsl",ec);
}
bool entrarNaRaizDoJogo(const char* argv0){
    namespace fs=std::filesystem;
    std::error_code ec;
    std::vector<fs::path> bases{fs::current_path(ec)};
    fs::path exe=fs::read_symlink("/proc/self/exe",ec);  // Linux; em outros sistemas usa argv[0]
    if(ec||exe.empty())exe=fs::absolute(fs::u8path(argv0?argv0:""),ec);
    if(!exe.empty())bases.push_back(exe.parent_path());
    for(const auto& b:bases)
        for(const fs::path& c:{b,b/".."/".."})
            if(ehRaizDoJogo(c)){fs::current_path(c,ec);if(!ec)return true;}
    return false;
}

std::string read_text(const std::string& path) {
    std::ifstream f(path); if(!f) return {};
    std::ostringstream s; s<<f.rdbuf(); return s.str();
}
GLuint compile(GLenum type, const std::string& source) {
    GLuint s=glCreateShader(type); const char* p=source.c_str();
    glShaderSource(s,1,&p,nullptr);glCompileShader(s);
    GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok) {char msg[2048];glGetShaderInfoLog(s,sizeof(msg),nullptr,msg);std::cerr<<"Shader: "<<msg<<'\n';glDeleteShader(s);return 0;}
    return s;
}
GLuint create_program() {
    auto vs=compile(GL_VERTEX_SHADER,read_text("src/preview_vertex.glsl"));
    auto fs=compile(GL_FRAGMENT_SHADER,read_text("src/preview_fragment.glsl"));
    if(!vs||!fs) return 0;
    GLuint id=glCreateProgram();glAttachShader(id,vs);glAttachShader(id,fs);glLinkProgram(id);
    GLint ok=0;glGetProgramiv(id,GL_LINK_STATUS,&ok);
    if(!ok) {char msg[2048];glGetProgramInfoLog(id,sizeof(msg),nullptr,msg);std::cerr<<"Link: "<<msg<<'\n';glDeleteProgram(id);id=0;}
    glDeleteShader(vs);glDeleteShader(fs);return id;
}
// atlas=true: color-atlas textures (one flat cell per material). No mipmaps, so distant
// levels never blend neighbouring cells into the wrong color.
GLuint load_texture(const char* file, bool atlas=false) {
    int w=0,h=0,ch=0;stbi_set_flip_vertically_on_load(true);
    unsigned char* pix=stbi_load(file,&w,&h,&ch,0);
    if(!pix) {std::cerr<<"Textura indisponivel: "<<file<<'\n';return 0;}
    GLenum format=ch==4?GL_RGBA:ch==3?GL_RGB:GL_RED;
    GLuint t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
    glTexImage2D(GL_TEXTURE_2D,0,format,w,h,0,format,GL_UNSIGNED_BYTE,pix);
    if(!atlas)glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,atlas?GL_CLAMP_TO_EDGE:GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,atlas?GL_CLAMP_TO_EDGE:GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,atlas?GL_NEAREST:GL_NEAREST_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    stbi_image_free(pix);return t;
}

// Render objects reuse the mesh data while each instance has an independent Model matrix.
// Material Blinn-Phong por objeto: ks escala o termo especular e shininess e o expoente q
// de (n.h)^q. Expoente alto = brilho pequeno e intenso (metal, plastico, agua); baixo = brilho
// largo e fraco (tijolo, tecido, pelo).
struct Material { float ks, shininess; };
namespace mat {
constexpr Material PADRAO  {.28f, 24.f};
constexpr Material PELO    {.06f,  8.f};
constexpr Material PELE    {.20f, 16.f};
constexpr Material TECIDO  {.05f,  6.f};
constexpr Material TIJOLO  {.04f,  4.f};
constexpr Material CONCRETO{.07f,  6.f};
constexpr Material ASFALTO {.12f, 10.f};
constexpr Material METAL   {.85f, 64.f};
constexpr Material PLACA   {.35f, 20.f};
constexpr Material PLASTICO{.60f, 48.f};
constexpr Material VERNIZ  {.95f, 96.f};
constexpr Material AGUA    {1.3f,128.f};
constexpr Material CASCA   {.05f,  6.f};
constexpr Material FOLHAGEM{.10f, 10.f};
}
// Partes rigidas da Teodora (scripts/separar_partes_glb.py a partir do esqueleto do modelo CC0),
// na ordem de data/teodora_partes.txt. O corpo e a raiz; as outras partes sao filhas dele.
enum TeodoraParte { T_CORPO, T_CABECA, T_CAUDA, T_PATA_DE, T_PATA_DD, T_PATA_TE, T_PATA_TD, TEODORA_PARTES };
const char* const TEODORA_ARQUIVOS[TEODORA_PARTES]={"corpo","cabeca","cauda","pata_de","pata_dd","pata_te","pata_td"};
// Le "parte x y z" por linha (comentarios com #), na ordem de TEODORA_ARQUIVOS.
bool loadPivots(const std::string& path,glm::vec3 out[TEODORA_PARTES]){
    std::istringstream in(read_text(path));
    std::string line,name;int found=0;
    while(std::getline(in,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream ls(line);glm::vec3 p;
        if(!(ls>>name>>p.x>>p.y>>p.z))return false;
        for(int i=0;i<TEODORA_PARTES;i++)if(name==TEODORA_ARQUIVOS[i]){out[i]=p;found|=1<<i;}
    }
    return found==(1<<TEODORA_PARTES)-1;
}
struct Render {
    GLuint program=0, groundTex=0, brickTex=0, metalTex=0, smokeTex=0;
    // Default 2D texture for every object without an image of its own (see draw()).
    GLuint detailTex=0;
    // INF Campus do Vale map meshes (1 VAO/VBO per material, generated by tools/generate_campus_map.py).
    Mesh campusTijolo,campusConcreto,campusPiso,campusMetal,campusVegetacao,campusPlacaInf,campusPlacas,campusTronco,campusCopa;
    GLuint campusTijoloTex=0,campusConcretoTex=0,campusPisoTex=0,campusMetalTex=0,campusMatoTex=0,placaInfTex=0,
           placasTex=0,cascaTex=0,copaTex=0;
    Mesh cube,sphere,droplet,chadSkin,chadHair,chadTank,chadShort;
    // Low-poly CC0 models converted by scripts/converter_glb_obj.py (see data/FONTES.txt).
    // Each one has its own 2D color-atlas texture, addressed by the OBJ texture coordinates.
    static constexpr int BETINHA_MODELS=3;
    Mesh teodora[TEODORA_PARTES],betinha[BETINHA_MODELS],drone,churu;
    glm::vec3 teodoraPivo[TEODORA_PARTES];
    GLuint teodoraTex=0,betinhaTex[BETINHA_MODELS]={0,0,0},droneTex=0,churuTex=0;
    GLuint quadVao=0, quadVbo=0;
    GLint uModel=-1,uColor=-1,uTile=-1,uBoxUV=-1,uObjectScale=-1,uAlpha=-1,uSmoke=-1,uTime=-1,uKs=-1,uShininess=-1;
    glm::vec3 currentCam{0,1,10};
    bool init(){
        program=create_program();if(!program)return false;
        if(!cube.load("data/cube.obj")||!sphere.load("data/sphere.obj")||!droplet.load("data/droplet.obj")||
           !chadSkin.load("data/chad_skin.obj")||!chadHair.load("data/chad_hair.obj")||
           !chadTank.load("data/chad_tank.obj")||!chadShort.load("data/chad_short.obj"))return false;
        const char* betinhaFiles[BETINHA_MODELS]={"betinha_casual","betinha_vestido","betinha_loira"};
        for(int i=0;i<TEODORA_PARTES;i++)
            if(!teodora[i].load(std::string("data/teodora_")+TEODORA_ARQUIVOS[i]+".obj"))return false;
        if(!loadPivots("data/teodora_partes.txt",teodoraPivo))return false;
        if(!drone.load("data/drone.obj")||!churu.load("data/churu.obj"))return false;
        teodoraTex=load_texture("data/teodora.png",true);
        droneTex=load_texture("data/drone.png",true);
        churuTex=load_texture("data/churu.png",true);
        for(int i=0;i<BETINHA_MODELS;i++){
            std::string base=std::string("data/")+betinhaFiles[i];
            if(!betinha[i].load(base+".obj"))return false;
            betinhaTex[i]=load_texture((base+".png").c_str(),true);
            if(!betinhaTex[i])return false;
        }
        if(!teodoraTex||!droneTex||!churuTex)return false;
        groundTex=load_texture("data/rocky_terrain_02_diff_1k.jpg");
        brickTex=load_texture("data/red_brick_diff_1k.jpg");
        metalTex=load_texture("data/metal.png");
        detailTex=load_texture("data/detalhe.png");
        if(!campusTijolo.load("data/campus_tijolo.obj")||!campusConcreto.load("data/campus_concreto.obj")||
           !campusPiso.load("data/campus_piso.obj")||!campusMetal.load("data/campus_metal.obj")||
           !campusVegetacao.load("data/campus_vegetacao.obj")||!campusPlacaInf.load("data/campus_placa_inf.obj")||
           !campusPlacas.load("data/campus_placas.obj")||!campusTronco.load("data/campus_tronco.obj")||
           !campusCopa.load("data/campus_copa.obj"))return false;
        campusTijoloTex=load_texture("data/campus_tijolo.png");
        campusConcretoTex=load_texture("data/campus_concreto.png");
        campusPisoTex=load_texture("data/campus_asfalto.png");
        campusMetalTex=load_texture("data/campus_metal.png");
        campusMatoTex=load_texture("data/campus_mato.png",true);
        placaInfTex=load_texture("data/placa_inf.png",true);
        placasTex=load_texture("data/placas_predios.png",true);
        cascaTex=load_texture("data/campus_casca.png");
        copaTex=load_texture("data/campus_copa.png");
        if(!campusTijoloTex||!campusConcretoTex||!campusPisoTex||!campusMetalTex||!campusMatoTex||!placaInfTex||
           !placasTex||!cascaTex||!copaTex)return false;
        glUseProgram(program);
        uModel=glGetUniformLocation(program,"uModel");uColor=glGetUniformLocation(program,"uColor");
        uTile=glGetUniformLocation(program,"uTile");
        uBoxUV=glGetUniformLocation(program,"uBoxUV");uObjectScale=glGetUniformLocation(program,"uObjectScale");
        uKs=glGetUniformLocation(program,"uKs");uShininess=glGetUniformLocation(program,"uShininess");
        uAlpha=glGetUniformLocation(program,"uAlpha");uSmoke=glGetUniformLocation(program,"uSmoke");uTime=glGetUniformLocation(program,"uTime");
        glUniform1f(uAlpha,1.f);glUniform1i(uSmoke,0);
        glUniform1i(glGetUniformLocation(program,"uTexture"),0);
        glUniform3f(glGetUniformLocation(program,"uSunDirection"),-.55f,.42f,-.72f);
        // Quad plano (-0.5..0.5) para particulas de fumaca
        float qv[]={
            -.5f,-.5f,0, 0,0,  .5f,-.5f,0, 1,0,  .5f, .5f,0, 1,1,
            -.5f,-.5f,0, 0,0,  .5f, .5f,0, 1,1, -.5f, .5f,0, 0,1
        };
        glGenVertexArrays(1,&quadVao);glGenBuffers(1,&quadVbo);
        glBindVertexArray(quadVao);glBindBuffer(GL_ARRAY_BUFFER,quadVbo);
        glBufferData(GL_ARRAY_BUFFER,sizeof(qv),qv,GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)0);
        glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(3*sizeof(float)));
        glBindVertexArray(0);
                // Textura pixel-art 48x64 de pluma de fumaca em espiral (funil invertido com contorno nitido)
        constexpr int SW=48, SH=64;
        std::vector<int> grid(SW*SH, 0);
        auto inPlume = [&](int px, int py) -> bool {
            float v = (py + 0.5f) / float(SH);
            if (v < 0.03f || v > 0.97f) return false;
            float center = 0.50f + 0.14f * std::sin(v * 11.5f - 0.6f) * (1.0f - 0.25f * v);
            float lobes = 1.0f + 0.28f * std::sin(v * 16.0f + 0.4f);
            float halfW = (0.04f + 0.36f * std::pow(v, 0.85f)) * lobes;
            if (v > 0.86f) {
                float topT = (v - 0.86f) / 0.11f;
                halfW *= std::sqrt(std::max(0.0f, 1.0f - topT * topT));
            }
            float u = (px + 0.5f) / float(SW);
            return std::abs(u - center) <= halfW;
        };
        for(int y=0;y<SH;y++)for(int x=0;x<SW;x++){
            if(!inPlume(x,y)) continue;
            bool edge = !inPlume(x-1,y) || !inPlume(x+1,y) || !inPlume(x,y-1) || !inPlume(x,y+1);
            if(edge) { grid[y*SW+x] = 1; continue; }
            float v = (y + 0.5f) / float(SH);
            float u = (x + 0.5f) / float(SW);
            float fold = std::sin(v * 17.0f + u * 8.0f);
            if(fold > 0.35f) grid[y*SW+x] = 3;
            else if(fold < -0.35f) grid[y*SW+x] = 4;
            else grid[y*SW+x] = 2;
        }
        std::vector<unsigned char> pix(SW*SH*4, 0);
        for(int i=0;i<SW*SH;i++){
            int c = grid[i];
            if(c == 0) continue;
            unsigned char r=0,g=0,b=0;
            if(c == 1)      { r=28;  g=58;  b=24;  }
            else if(c == 2) { r=110; g=215; b=88;  }
            else if(c == 3) { r=175; g=255; b=130; }
            else            { r=68;  g=155; b=56;  }
            pix[i*4+0]=r; pix[i*4+1]=g; pix[i*4+2]=b; pix[i*4+3]=255;
        }
        glGenTextures(1,&smokeTex);glBindTexture(GL_TEXTURE_2D,smokeTex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,SW,SH,0,GL_RGBA,GL_UNSIGNED_BYTE,pix.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        return groundTex&&brickTex&&metalTex&&smokeTex&&detailTex;
    }
    void begin(const glm::mat4& view,const glm::mat4& projection,const glm::vec3& cam){
        currentCam=cam;glUseProgram(program);glUniform1i(uSmoke,0);glUniform1f(uAlpha,1.f);material(mat::PADRAO);
        glUniformMatrix4fv(glGetUniformLocation(program,"uView"),1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(program,"uProjection"),1,GL_FALSE,glm::value_ptr(projection));
        glUniform3fv(glGetUniformLocation(program,"uCameraPosition"),1,glm::value_ptr(cam));
    }
    // Every object is texture-mapped. tiles: texture repetitions. With boxSize != 0 the UV is a
    // planar projection of the object coordinates scaled by that size (meters), so tiles becomes
    // repetitions per meter and the image never stretches. texture=0 means "no image of its own":
    // the detail texture (data/detalhe.png) is used, projected per meter, tinted by color.
    void draw(const Mesh& mesh,const glm::mat4& transform,glm::vec3 color,GLuint texture=0,float tiles=1,
              glm::vec3 boxSize=glm::vec3(0))const{
        if(!texture){texture=detailTex;tiles=1;if(boxSize==glm::vec3(0))boxSize=glm::vec3(1);}
        glUniformMatrix4fv(uModel,1,GL_FALSE,glm::value_ptr(transform));
        glUniform3fv(uColor,1,glm::value_ptr(color));
        glUniform1f(uTile,tiles);
        glUniform1i(uBoxUV,boxSize!=glm::vec3(0));glUniform3fv(uObjectScale,1,glm::value_ptr(boxSize));
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);mesh.draw();
    }
    void material(Material m)const{glUniform1f(uKs,m.ks);glUniform1f(uShininess,m.shininess);}
    // Material valido ate o fim do escopo; depois volta ao padrao.
    struct MaterialScope{
        const Render& r;
        MaterialScope(const Render& render,Material m):r(render){r.material(m);}
        ~MaterialScope(){r.material(mat::PADRAO);}
    };
    void box(glm::mat4 parent,glm::vec3 local,glm::vec3 size,glm::vec3 color,
        float rx=0,float ry=0,float rz=0,GLuint texture=0,float perMeter=1)const{
        glm::mat4 m=cg::model(parent,local,size,rx,ry,rz)*cg::translate({0,.5f,0});
        draw(cube,m,color,texture,perMeter,size);
    }
    void ball(glm::mat4 parent,glm::vec3 local,glm::vec3 size,glm::vec3 color)const{
        draw(sphere,cg::model(parent,local,size),color,0,1,size);
    }
    // Orienta a gota 3D (bulbo em -Y, ponta afilada em +Y) ao longo de -vel usando apenas cg::rotate_y/x.
    static glm::mat4 dropletModelMatrix(glm::vec3 pos,glm::vec3 vel,glm::vec3 size){
        glm::vec3 axis=glm::length(vel)>1e-4f?glm::normalize(-vel):glm::vec3(0.f,1.f,0.f);
        float horiz=std::hypot(axis.x,axis.z);
        float tilt=std::atan2(horiz,axis.y);
        float yaw=horiz>1e-5f?std::atan2(axis.x,axis.z):0.f;
        return cg::translate(pos)*cg::rotate_y(yaw)*cg::rotate_x(tilt)*cg::scale(size);
    }
    void drop(glm::vec3 pos,glm::vec3 vel,glm::vec3 size,glm::vec3 color)const{
        draw(droplet,dropletModelMatrix(pos,vel,size),color,0,1,size);
    }
    void auraRadar(glm::vec3 worldPos,float radius,float timePhase,glm::vec3 tint,float alpha)const{
        // Horizontal disc perpendicular to the Chad's Y axis, spanning exact radius (5.0 m).
        glm::mat4 m=cg::translate(worldPos)*cg::rotate_x(-PI*.5f)*cg::scale({radius*2.f,radius*2.f,1.f});
        glUniformMatrix4fv(uModel,1,GL_FALSE,glm::value_ptr(m));
        glUniform3fv(uColor,1,glm::value_ptr(tint));
        glUniform1f(uAlpha,alpha);
        glUniform1f(uTime,timePhase);
        glUniform1i(uSmoke,2);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,detailTex);
        glBindVertexArray(quadVao);glDrawArrays(GL_TRIANGLES,0,6);glBindVertexArray(0);
        glUniform1i(uSmoke,0);glUniform1f(uAlpha,1.f);
    }
    void smokePlume(glm::vec3 worldPos,float width,float height,float timePhase,glm::vec3 tint,float alpha)const{
        glm::vec3 toCam=currentCam-worldPos;toCam.y=0;
        float yaw=glm::length(toCam)>.001f?std::atan2(toCam.x,toCam.z):0.f;
        glm::mat4 m=cg::translate(worldPos)*cg::rotate_y(yaw)*cg::scale({width,height,1.f});
        glUniformMatrix4fv(uModel,1,GL_FALSE,glm::value_ptr(m));
        glUniform3fv(uColor,1,glm::value_ptr(tint));
        glUniform1f(uAlpha,alpha);
        glUniform1f(uTime,timePhase);
        glUniform1i(uSmoke,1);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,smokeTex);
        glBindVertexArray(quadVao);glDrawArrays(GL_TRIANGLES,0,6);glBindVertexArray(0);
        glUniform1i(uSmoke,0);glUniform1f(uAlpha,1.f);
    }
    void drawCutout(const Mesh& mesh,const glm::mat4& transform,glm::vec3 color,GLuint texture)const{
        glDisable(GL_CULL_FACE);
        glUniform1i(uSmoke,3);
        draw(mesh,transform,color,texture,1.f);
        glUniform1i(uSmoke,0);
        glEnable(GL_CULL_FACE);
    }
    void drawSky(float timePhase)const{
        // Apocalyptic DOOM skybox cube centered on camera (radius 45 m < far=120 m).
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glm::mat4 m=cg::translate(currentCam)*cg::scale({90.f,90.f,90.f});
        glUniformMatrix4fv(uModel,1,GL_FALSE,glm::value_ptr(m));
        glUniform1f(uTime,timePhase);
        glUniform1i(uSmoke,4);
        cube.draw();
        glUniform1i(uSmoke,0);
        glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
    }
    void destroy(){
      cube.destroy();sphere.destroy();droplet.destroy();chadSkin.destroy();chadHair.destroy();chadTank.destroy();chadShort.destroy();
      campusTijolo.destroy();campusConcreto.destroy();campusPiso.destroy();campusMetal.destroy();campusVegetacao.destroy();campusPlacaInf.destroy();
      campusPlacas.destroy();campusTronco.destroy();campusCopa.destroy();
      for(auto& m:teodora)m.destroy();
      drone.destroy();churu.destroy();
      for(int i=0;i<BETINHA_MODELS;i++){betinha[i].destroy();if(betinhaTex[i])glDeleteTextures(1,&betinhaTex[i]);}
      // glDelete* ignora nomes 0, então texturas não carregadas podem entrar na lista.
      GLuint textures[]={teodoraTex,droneTex,churuTex,campusTijoloTex,campusConcretoTex,campusPisoTex,campusMetalTex,
                         campusMatoTex,placaInfTex,placasTex,cascaTex,copaTex,groundTex,brickTex,metalTex,detailTex,smokeTex};
      glDeleteTextures(sizeof(textures)/sizeof(textures[0]),textures);
      if(quadVbo)glDeleteBuffers(1,&quadVbo);
      if(quadVao)glDeleteVertexArrays(1,&quadVao);
      if(program)glDeleteProgram(program);
    }
};

struct Cat {
    glm::vec3 pos={0,0,18.5f},scaleAnim={1.f,1.f,1.f};float yaw=0,walkPhase=0,motion=0,scaleTimer=0;
    bool alert=false;float swipe=0; // alert: dentro da Aura Chad; swipe: patada em andamento (0..1)
    void triggerDamageScale(){scaleAnim={1.26f,.72f,1.26f};scaleTimer=.30f;}
    void triggerActionScale(){scaleAnim={1.14f,1.20f,1.14f};scaleTimer=.22f;}
    void updateAnimation(float speed,float dt){
        if(speed>.01f){walkPhase+=(speed>4.5f?13.f:8.f)*dt;motion=std::min(1.f,motion+dt*7);}
        else motion=std::max(0.f,motion-dt*9);
        if(scaleTimer>0){
            scaleTimer=std::max(0.f,scaleTimer-dt);
            float k=clamp(dt*10.f,0.f,1.f);
            scaleAnim=scaleAnim*(1.f-k)+glm::vec3(1.f)*k;
            if(scaleTimer==0.f)scaleAnim={1.f,1.f,1.f};
        }
    }
    // Transformacao local de uma parte: rotacao/escala em torno do pivo da sua junta.
    static glm::mat4 aroundPivot(const glm::vec3& pivot,const glm::mat4& local){
        return cg::translate(pivot)*local*cg::translate(-pivot);
    }
    // Matrizes de modelo das 7 partes. Hierarquia: raiz (posicao, direcao e escala do jogo)
    // -> corpo -> cabeca, cauda e patas. Andando, as patas trotam em pares diagonais; parada,
    // ela respira e olha em volta; a cauda balanca sempre e fica eriçada e tremendo no modo ataque.
    void partMatrices(const Render& r,float t,glm::mat4 out[TEODORA_PARTES])const{
        const glm::vec3* pv=r.teodoraPivo;
        float idle=1.f-motion;
        float bob=.035f*std::sin(walkPhase*2)*motion;
        glm::mat4 root=cg::translate(pos+glm::vec3(0,bob,0))*cg::rotate_y(yaw)*cg::scale(scaleAnim);
        float waddle=.05f*std::sin(walkPhase)*motion;
        float breathe=1.f+.018f*std::sin(t*2.4f)*idle;
        glm::mat4 body=root*aroundPivot(pv[T_CORPO],cg::rotate_z(waddle)*cg::scale({1.f,breathe,1.f}));
        out[T_CORPO]=body;
        float look=(alert?.10f:.28f)*std::sin(t*.55f)*idle;
        float nod=.06f*std::sin(walkPhase*2)*motion+(alert?.10f:0.f);
        out[T_CABECA]=body*aroundPivot(pv[T_CABECA],cg::rotate_y(look)*cg::rotate_x(nod));
        float wag=alert?.07f*std::sin(t*19.f):(.32f*idle+.16f*motion)*std::sin(t*(2.4f+3.6f*motion));
        float curl=alert?-.18f:-.12f*std::sin(t*1.3f);
        float puff=alert?1.28f:1.f;
        out[T_CAUDA]=body*aroundPivot(pv[T_CAUDA],cg::rotate_z(wag)*cg::rotate_x(curl)*cg::scale({puff,1.f,puff}));
        float stride=.55f*motion*std::sin(walkPhase);
        float raise=1.25f*swipe;
        out[T_PATA_DE]=body*aroundPivot(pv[T_PATA_DE],cg::rotate_x(stride));
        out[T_PATA_TD]=body*aroundPivot(pv[T_PATA_TD],cg::rotate_x(stride));
        out[T_PATA_DD]=body*aroundPivot(pv[T_PATA_DD],cg::rotate_x(swipe>0.f?raise:-stride));
        out[T_PATA_TE]=body*aroundPivot(pv[T_PATA_TE],cg::rotate_x(-stride));
    }
    void draw(const Render& r,float t)const{
        // Malha CC0 texturizada separada em partes (data/teodora_*.obj), animada por hierarquia.
        glm::mat4 m[TEODORA_PARTES];
        partMatrices(r,t,m);
        Render::MaterialScope fur(r,mat::PELO);
        for(int i=0;i<TEODORA_PARTES;i++)r.draw(r.teodora[i],m[i],glm::vec3(1.f),r.teodoraTex);
    }
};

struct Beta {
    glm::vec3 pos;int hp=3;bool saved=false;float alert=0;
    int model=0;float facing=0; // which of the Render::betinha meshes, and the base heading
    bool alive()const{return !saved&&hp>0;}
    void draw(const Render& r,float t)const{
        if(!alive())return;
        glm::mat4 root=cg::translate(pos)*cg::rotate_y(facing+.18f*std::sin(t));
        r.material(mat::PELE);
        r.draw(r.betinha[model],root,glm::vec3(1.f),r.betinhaTex[model]);
        r.material(mat::PLASTICO);
        glm::vec3 beacon=alert>0?glm::vec3(1,.14f,.13f):glm::vec3(.2f,1.f,.57f);
        r.ball(glm::mat4(1),pos+glm::vec3(0,2.25f+.1f*std::sin(t*3),0),{.14f,.14f,.14f},beacon);
        r.material(mat::PADRAO);
    }
};
// SPEC.md: maquina de estados explicita dos Chads (PATRULHA, PERSEGUICAO, ATAQUE).
enum class ChadState { PATRULHA, PERSEGUICAO, ATAQUE };
struct Chad {
    glm::vec3 pos,origin;
    std::vector<glm::vec3> waypoints;
    int waypointIdx=0;
    ChadState state=ChadState::PATRULHA;
    int targetBeta=-1;
    bool targetingCat=false;
    float speed=1.8f,phase=0,heading=0,cooldown=0,redpillCooldown=3.5f,attackPoseTimer=0.f;
    float stuckTimer=0.f,avoidTimer=0.f;
    glm::vec3 avoidDir{1.f,0.f,0.f};
    int hp=2;
    bool alive()const{return hp>0;}
    void draw(const Render& r,float t)const{
        if(!alive())return;
        float bob=.045f*std::sin(phase*2.f);
        float sway=.06f*std::sin(phase);
        glm::mat4 root=cg::translate(pos+glm::vec3(0,bob,0))*cg::rotate_y(heading)*cg::rotate_z(sway);
        // Pele oleosa do Chad brilha mais que a camiseta e o short de tecido.
        r.material(mat::PELE);
        r.draw(r.chadSkin,  root, {.89f,.65f,.49f});
        r.material(mat::TECIDO);
        r.draw(r.chadHair,  root, {.25f,.16f,.10f});
        r.draw(r.chadTank,  root, {.18f,.19f,.21f});
        r.draw(r.chadShort, root, {.92f,.93f,.95f});
        r.material(mat::PLASTICO);
        // Floating state beacon: amber=PATRULHA, crimson=PERSEGUICAO, bright pulsing magenta-red=ATAQUE.
        glm::vec3 beaconCol={1.f,.62f,.18f};
        float beaconRad=.13f;
        if(state==ChadState::PERSEGUICAO){beaconCol={1.f,.14f,.10f};beaconRad=.145f;}
        else if(state==ChadState::ATAQUE){beaconCol={1.f,.05f,.42f};beaconRad=.17f+.025f*std::sin(t*14.f);}
        r.ball(glm::mat4(1),pos+glm::vec3(0,2.95f+.09f*std::sin(t*3),0),
          {beaconRad,beaconRad,beaconRad},beaconCol);
        r.material(mat::PADRAO);
    }
    void drawAura(const Render& r,float t)const{
        if(!alive())return;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        // Aura Chad: circulo horizontal quase transparente na altura da cintura (y=1.02) com efeito radar de 0 a 5 m.
        r.auraRadar({pos.x,1.02f,pos.z},5.0f,t,{.20f,.96f,.36f},.48f);
        // Fedor do Chad: plumas pixel-art em espiral subindo da cintura (y=0.95) ate acima da cabeca (y=2.95)
        for(int i=0;i<3;i++){
            float ang = t*1.4f + i*(2.f*PI/3.f);
            float rad = 0.28f;
            float bobY = 0.08f * std::sin(t*2.6f + i*2.1f);
            glm::vec3 base = pos + glm::vec3(std::cos(ang)*rad, 1.92f + bobY, std::sin(ang)*rad);
            float w = (i==1 ? -0.95f : 0.95f);
            r.smokePlume(base, w, 1.95f, t + i*1.7f, {0.95f, 1.0f, 0.90f}, 0.42f);
        }
        glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};
struct Drone {
    float u=0.15f,speed=.10f,clock=.2f,yaw=0.f,spotCooldown=0.f;
    bool spotting=false;
    glm::vec3 p0{-14,6.2f,10},p1{-3,6.9f,-1},p2{14,6.4f,-10},p3{2,6.3f,-20};
    glm::vec3 pos={-10,6.3f,8};
    void update(float dt){
        spotCooldown=std::max(0.f,spotCooldown-dt);
        clock+=dt*speed;
        // Cosine easing gives zero velocity at each endpoint, including the turnaround.
        u=.5f-.5f*std::cos(2.f*PI*clock);
        float v=1.f-u;
        pos=v*v*v*p0+3.f*v*v*u*p1+3.f*v*u*u*p2+u*u*u*p3;
        // Orient drone along the cubic Bezier tangent B'(u) * du/dt.
        glm::vec3 dB=3.f*v*v*(p1-p0)+6.f*v*u*(p2-p1)+3.f*u*u*(p3-p2);
        float duDt=PI*speed*std::sin(2.f*PI*clock);
        glm::vec3 vel=dB*duDt;
        if(vel.x*vel.x+vel.z*vel.z>1e-5f) yaw=std::atan2(-vel.x,-vel.z);
    }
    void draw(const Render& r,float)const{
        // Textured low-poly mesh (data/drone.obj, origin at its base): lowered by half its
        // height so the Bezier point is the drone's center. Turns reddish while it sees the cat.
        glm::mat4 root=cg::translate(pos)*cg::rotate_y(yaw)*cg::translate({0,-.48f,0});
        Render::MaterialScope metal(r,mat::METAL);
        r.draw(r.drone,root,spotting?glm::vec3(1.f,.55f,.5f):glm::vec3(1.f),r.droneTex);
    }
    void drawShadow(const Render& r)const{
        // Translucent surveillance shadow/footprint projected on the floor beneath the drone.
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glm::vec3 scanCol=spotting?glm::vec3(1.f,.12f,.08f):glm::vec3(.95f,.72f,.16f);
        glUniform1f(r.uAlpha,spotting?.28f:.18f);
        r.ball(glm::mat4(1),{pos.x,.035f,pos.z},{2.55f,.022f,2.55f},scanCol);
        glUniform1f(r.uAlpha,1.f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};
struct Puddle {
    glm::vec3 pos;float radius=1.15f,phase=0.f;
    void draw(const Render& r,float t)const{
        // Translucent textured water puddle on the floor with variable radius and animated ripple.
        float ripple=1.f+.04f*std::sin(t*2.8f+phase);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        Render::MaterialScope water(r,mat::AGUA);
        glUniform1f(r.uAlpha,.46f);
        r.ball(glm::mat4(1),{pos.x,.018f,pos.z},{radius*2.f,0.024f,radius*2.f},{.16f,.58f,.90f});
        glUniform1f(r.uAlpha,.30f);
        r.ball(glm::mat4(1),{pos.x,.026f,pos.z},{radius*1.25f*ripple,0.018f,radius*1.25f*ripple},{.48f,.86f,1.f});
        glUniform1f(r.uAlpha,1.f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};
struct Churu {
    glm::vec3 pos;float spin=0.f,phase=0.f;bool collected=false;
    bool active()const{return !collected;}
    void update(float dt){if(active())spin+=2.4f*dt;}
    void draw(const Render& r,float t)const{
        if(!active())return;
        float hover=.40f+.08f*std::sin(t*3.f+phase);
        glm::mat4 root=cg::translate(pos+glm::vec3(0,hover,0))*cg::rotate_y(spin)*cg::rotate_z(.22f)*cg::scale({1.35f,1.35f,1.35f});
        r.material(mat::PLASTICO);
        r.draw(r.churu,root,glm::vec3(1.f),r.churuTex);
        r.material(mat::PADRAO);
        // Subtle golden ground glow so the rotating Churu stands out in the corridor.
        r.ball(glm::mat4(1),{pos.x,.04f,pos.z},{.42f,.03f,.42f},{1.f,.82f,.22f});
    }
};
struct Redpill {
    glm::vec3 pos,velocity;float life=2.6f,spin=0.f;
    void update(float dt){pos+=velocity*dt;life-=dt;spin+=7.5f*dt;}
    void draw(const Render& r)const{
        float yaw=std::atan2(-velocity.x,-velocity.z);
        glm::mat4 root=cg::translate(pos)*cg::rotate_y(yaw)*cg::rotate_z(spin);
        // Two-tone 3D Redpill capsule (crimson + bright red-white tip), passes through walls per SPEC.
        Render::MaterialScope glossy(r,mat::VERNIZ);
        r.ball(root,{0,0,-.09f},{.14f,.14f,.20f},{.96f,.07f,.09f});
        r.ball(root,{0,0, .09f},{.14f,.14f,.18f},{.96f,.74f,.74f});
    }
};
struct Projectile {glm::vec3 pos,velocity;float life=2.f;};
enum class ParticleKind { SPARK, WATER, BLOOD };
struct Particle {glm::vec3 pos,vel,color;float life=.46f;ParticleKind kind=ParticleKind::SPARK;};

// Dois mapas alternados pelas fases: o Campus do Vale externo (tools/generate_campus_map.py) e o
// corredor interno de tijolos do prototipo original (fachadas, pilares e barricadas em zigue-zague).
enum class Mapa { CAMPUS, CORREDOR };
struct MapaInfo {
    const char* nome;
    float minX,maxX,minZ,maxZ;          // limites jogaveis (faces internas das paredes perimetrais)
    float spawnX0,spawnX1,spawnZ0,spawnZ1; // regiao de sorteio de Betinhas, Chads e Churus
    float pocaZ1;                       // limite em z das pocas d'agua
    glm::vec3 catSpawn;
    glm::vec3 drone[2][4];              // pontos de controle das 2 curvas de Bezier cubicas
};
const MapaInfo& mapaInfo(Mapa m){
    static const MapaInfo campus{"CAMPUS DO VALE",-22.f,22.f,-25.5f,21.5f, -21.f,21.f,-24.3f,16.f, 18.f,{0,0,18.5f},
        {{{-14,6.2f,10},{-3,6.9f,-1},{14,6.4f,-10},{2,6.3f,-20}},
         {{14,6.3f,11},{2,6.9f,0},{-14,6.5f,-12},{-3,6.3f,-21}}}};
    static const MapaInfo corredor{"CORREDOR DO INF",-9.55f,9.55f,-30.5f,12.5f, -8.6f,8.6f,-29.f,-3.f, 4.f,{0,0,8.f},
        {{{-5,4.2f,-12},{-1,6.f,-7},{5,5.1f,-23},{-3,4.7f,-25}},
         {{5,4.4f,-8},{-3,5.8f,-14},{-5,4.9f,-24},{4,4.6f,-27}}}};
    return m==Mapa::CORREDOR?corredor:campus;
}
// Fases impares no campus externo, pares no corredor interno (menor e mais apertado, para quando
// a fase ja tem mais Chads ativos).
Mapa mapaDaFase(int F){return (std::max(1,F)%2==0)?Mapa::CORREDOR:Mapa::CAMPUS;}

std::vector<WallAABB> makeWalls(Mapa m=Mapa::CAMPUS){
    if(m==Mapa::CORREDOR){
        // Os 4 primeiros sao as paredes perimetrais (usadas por walkableMapArea).
        std::vector<WallAABB> w={
         {-10,-9.55f,-31,13},{9.55f,10,-31,13},
         {-10,10,-31,-30.5f},{-10,10,12.5f,13},
         {-8.9f,-2.8f,-8.3f,-7.55f},{2.6f,8.95f,-19.5f,-18.85f},
         {-1.6f,1.6f,-27.2f,-26.35f},
        };
        for(float z:{6.f,-.5f,-13.f,-22.f})for(float x:{-6.5f,6.5f})
           w.push_back({x-.4f,x+.4f,z-.4f,z+.4f});
        // Bancos solidos (assento 1,70 x 0,55 + encosto em z=-2,1) e caixotes laterais (x=+-8, z=-12/-23,5).
        for(float x:{-4.5f,4.5f})w.push_back({x-.90f,x+.90f,-2.42f,-1.78f});
        for(float x:{-8.0f,8.0f})for(float z:{-12.f,-23.5f})
           w.push_back({x-.64f,x+.64f,z-.60f,z+.60f});
        return w;
    }
    return {
        #include "campus_walls.inc"
    };
}
float walkableMapArea(const std::vector<WallAABB>& walls){
    if(walls.size()<4)return 0.f;
    float w=walls[1].minX-walls[0].maxX;
    float l=walls[3].minZ-walls[2].maxZ;
    float area=std::max(0.f,w*l);
    for(size_t i=4;i<walls.size();i++){
        area-=std::max(0.f,(walls[i].maxX-walls[i].minX)*(walls[i].maxZ-walls[i].minZ));
    }
    return std::max(0.f,area);
}
// Corredor interno do prototipo original (geometria igual a de antes do mapa do campus, PR #17).
void drawCorredor(const Render& r){
    glm::mat4 I(1);
    r.material(mat::ASFALTO);
    r.box(I,{0,-.34f,-9},{23,.65f,46},{.47f,.49f,.51f},0,0,0,r.groundTex,.45f);
    r.material(mat::PADRAO);
    r.box(I,{0,-.012f,-9},{17,.035f,45},{.46f,.49f,.50f},0,0,0,r.metalTex,.25f);
    // Fachadas de tijolo com passagens laterais e janelas.
    for(float side:{-1.f,1.f}){
        r.material(mat::TIJOLO);
        r.box(I,{side*10.5f,3.0f,-9},{1.75f,6.f,46},{.63f,.54f,.53f},0,0,0,r.brickTex,.5f);
        r.material(mat::CONCRETO);
        r.box(I,{side*9.65f,3.f,-9},{.19f,5.8f,45},{.30f,.30f,.36f},0,0,0,r.metalTex,.25f);
        r.material(mat::VERNIZ);
        for(int k=0;k<11;k++){
            float z=9.5f-k*3.6f;
            for(int level=0;level<2;level++){
               float y=1.65f+level*2.5f;
               r.box(I,{side*9.53f,y,z},{.045f,1.1f,1.8f},{.095f,.17f,.20f});
               r.box(I,{side*9.51f,y,z},{.055f,.045f,1.85f},{.39f,.32f,.29f});
            }
        }
        r.material(mat::METAL);
        for(float z:{6.f,-.5f,-13.f,-22.f}){
           r.box(I,{side*6.5f,2.25f,z},{.8f,4.5f,.8f},{.40f,.43f,.48f},0,0,0,r.metalTex,.25f);
           r.box(I,{side*6.5f,4.5f,z},{1.2f,.35f,1.1f},{.22f,.26f,.30f});
           r.box(I,{side*6.5f,2.9f,z+.47f},{.42f,.48f,.11f},{.68f,.14f,.13f});
        }
    }
    for(float z:{6.f,-.5f,-13.f,-22.f}){
        r.box(I,{0,4.5f,z},{14.f,.35f,.95f},{.25f,.29f,.33f},0,0,0,r.metalTex,.25f);
        r.box(I,{0,4.22f,z+.37f},{2.5f,.08f,.15f},{.84f,.27f,.12f});
    }
    // Barricadas em zigue-zague, que forcam um caminho de verdade.
    r.material(mat::TIJOLO);
    r.box(I,{-5.85f,1.3f,-7.93f},{6.1f,2.6f,.75f},{.52f,.46f,.46f},0,0,0,r.brickTex,.5f);
    r.box(I,{5.78f,1.3f,-19.18f},{6.3f,2.6f,.65f},{.44f,.43f,.44f},0,0,0,r.brickTex,.5f);
    r.material(mat::METAL);
    r.box(I,{0,.85f,-26.75f},{3.2f,1.7f,.80f},{.45f,.42f,.39f},0,0,0,r.metalTex,.25f);
    r.box(I,{0,4.0f,-30.5f},{20.f,1.f,.9f},{.20f,.25f,.28f});
    // Paredes do fundo, iguais as caixas de makeWalls(Mapa::CORREDOR) em z=-30,75 e z=+12,75.
    r.material(mat::TIJOLO);
    r.box(I,{0,3.0f,-30.85f},{20.5f,6.f,.7f},{.58f,.49f,.48f},0,0,0,r.brickTex,.5f);
    r.box(I,{0,3.0f,12.85f},{20.5f,6.f,.7f},{.58f,.49f,.48f},0,0,0,r.brickTex,.5f);
    // Luzes de seguranca, faixas de perigo e objetos no chao.
    r.material(mat::PLASTICO);
    for(float z:{3.f,-6.f,-15.f,-24.f}){
       r.box(I,{-.1f,.045f,z},{2.6f,.025f,.24f},{.78f,.54f,.12f});
       for(float side:{-1.f,1.f}){
          r.box(I,{side*8.7f,2.6f,z},{.17f,.45f,.35f},{.85f,.10f,.08f});
       }
    }
    for(float s:{-1.f,1.f}){
       r.material(mat::TECIDO);
       r.box(I,{s*4.5f,.4f,-2.1f},{1.7f,.18f,.55f},{.32f,.23f,.18f});
       r.box(I,{s*4.5f,.20f,-2.25f},{1.5f,.40f,.15f},{.28f,.23f,.20f});
       r.material(mat::METAL);
       for(float z:{-12.f,-23.5f}){
           r.box(I,{s*8.0f,.55f,z},{1.1f,1.1f,1.0f},{.34f,.40f,.44f},0,.19f,0,r.metalTex,.25f);
       }
    }
    // Painel holografico sobre o objetivo.
    r.material(mat::PLASTICO);
    r.box(I,{0,3.35f,-28.8f},{5.1f,.60f,.30f},{.24f,.58f,.43f});
    r.material(mat::PADRAO);
}
void drawEnvironment(const Render& r,float t,Mapa mapa,bool withSky=true){
    if(withSky)r.drawSky(t);
    if(mapa==Mapa::CORREDOR){drawCorredor(r);return;}
    glm::mat4 I(1);
    // 4 blocos penetraveis do INF + 7 blocos de entorno + passarelas + props em paleta DOOM.
    // Cada malha do campus tem seu material Blinn-Phong (tijolo e concreto foscos, metal brilhante).
    r.material(mat::ASFALTO);
    r.draw(r.campusPiso,     I,{.95f,.92f,.88f},r.campusPisoTex,    1.f);
    r.material(mat::CONCRETO);
    r.draw(r.campusConcreto, I,{.94f,.90f,.86f},r.campusConcretoTex,1.f);
    r.material(mat::TIJOLO);
    r.draw(r.campusTijolo,   I,{1.f, .92f,.86f},r.campusTijoloTex,  1.f);
    r.material(mat::METAL);
    r.draw(r.campusMetal,    I,{.95f,.88f,.82f},r.campusMetalTex,   1.f);
    r.material(mat::PLACA);
    r.draw(r.campusPlacaInf, I,{1.f, .98f,.95f},r.placaInfTex,      1.f);
    // Placas numeradas dos predios 43412 / 43424 e arvores low-poly do Campus do Vale.
    r.draw(r.campusPlacas,   I,{1.f, 1.f, 1.f}, r.placasTex,        1.f);
    r.material(mat::CASCA);
    r.draw(r.campusTronco,   I,{1.f, .95f,.90f},r.cascaTex,         1.f);
    r.material(mat::FOLHAGEM);
    r.draw(r.campusCopa,     I,{1.f, .96f,.90f},r.copaTex,          1.f);
    r.material(mat::PADRAO);
    if(withSky)r.drawCutout(r.campusVegetacao,I,{.92f,.90f,.82f},r.campusMatoTex);
}

// SPEC.md: calculo progressivo de spawns por fase F (iniciando em 1).
int phaseRescueGoal(int F){F=std::max(1,F);return std::min(2+F/2,5);}             // R(F) = min(2 + floor(F/2), 5)
int phaseTotalBetas(int F){return phaseRescueGoal(F)+1;}                          // B(F) = R(F) + 1
int phaseTotalChads(int F){F=std::max(1,F);return 3+2*(F-1);}                     // C(F) = 3 + 2(F - 1)
int phaseMaxActiveChads(int F){F=std::max(1,F);return std::min(2+(F-1)/2,5);}     // Cmax(F) = min(2 + floor((F-1)/2), 5)
int phaseDroneCount(int F){return F>=4?2:1;}                                      // 1 nas fases 1-3, 2 a partir da 4

struct Game {
  static constexpr int MAX_LIFE=9;
  static constexpr float MAX_HYDRATION=100.f;
  static constexpr float DEHYDRATION_DAMAGE_INTERVAL=8.f;
  static constexpr float MAX_PUDDLE_AREA_FRAC=0.015f;
  Cat cat;std::vector<Chad> chads;std::vector<Beta> betas;std::vector<Churu> churus;std::vector<Puddle> puddles;
  std::vector<Drone> drones;std::vector<Projectile> shots;std::vector<Redpill> redpills;std::vector<Particle> particles;
  Mapa mapa=Mapa::CAMPUS;
  std::vector<WallAABB> walls=makeWalls(mapa);
  const MapaInfo& info()const{return mapaInfo(mapa);}
  int life=MAX_LIFE,saved=0,rescueGoal=2,round=1,chadsTotal=3,chadsSpawned=0,chadsMaxActive=2;
  float time=0,hydration=MAX_HYDRATION,dehydrationTimer=0,waterFxTimer=0,contactInvuln=0,chadSpawnTimer=3.5f,attackCooldown=0,sonicCooldown=0,attackVisual=0,damageVisual=0,churuVisual=0;
  bool won=false,lost=false,fedorDetectado=false,drinkingWater=false;unsigned int particleSeed=713;
  std::mt19937 rng;unsigned int seed=0;
  explicit Game(unsigned int s=std::random_device{}(),int startPhase=1){seed=s;rng.seed(s);round=std::max(1,startPhase);reset(false,round);}
  float rand01(){return std::uniform_real_distribution<float>(0.f,1.f)(rng);}
  // Random walkable point inside the current map's spawn region (zMin/zMax NAN = map default).
  glm::vec3 randomSpawn(float radius,float minFromCat,const std::vector<glm::vec3>& others,float minFromOthers,
                        float zMin=NAN,float zMax=NAN){
    if(std::isnan(zMin))zMin=info().spawnZ0;
    if(std::isnan(zMax))zMax=info().spawnZ1;
    glm::vec3 p{0,0,.5f*(zMin+zMax)};
    const float xMin=info().spawnX0, xSpan=info().spawnX1-info().spawnX0;
    for(int attempt=0;attempt<450;attempt++){
      p={xMin+xSpan*rand01(),0,zMin+(zMax-zMin)*rand01()};
      if(collidesWithMap(p,radius,walls))continue;
      if(glm::distance(p,cat.pos)<minFromCat)continue;
      bool ok=true;for(auto& o:others)if(glm::distance(p,o)<minFromOthers){ok=false;break;}
      if(ok)return p;
    }
    return p;
  }
  void spawnChad(const std::vector<glm::vec3>& extraAvoid,float minFromCat,float graceCooldown){
    std::vector<glm::vec3> avoid=extraAvoid;
    for(const auto& b:betas)if(b.alive())avoid.push_back(b.pos);
    for(const auto& c:chads)if(c.alive())avoid.push_back(c.pos);
    // Keep Chads well away from Betinhas on spawn so Betinhas are not attacked immediately.
    glm::vec3 a=randomSpawn(.45f,minFromCat,avoid,3.f);
    const float xMin=info().spawnX0, xSpan=info().spawnX1-info().spawnX0;
    const float zMin=info().spawnZ0, zSpan=info().spawnZ1-zMin;
    for(float betaMin:{7.5f,5.5f}){
      bool picked=false;
      for(int attempt=0;attempt<240;attempt++){
        glm::vec3 cand={xMin+xSpan*rand01(),0,zMin+zSpan*rand01()};
        if(collidesWithMap(cand,.45f,walls))continue;
        if(glm::distance(cand,cat.pos)<minFromCat)continue;
        bool ok=true;
        for(const auto& o:avoid)if(glm::distance(cand,o)<3.f){ok=false;break;}
        if(ok)for(const auto& b:betas)if(b.alive()&&glm::distance(cand,b.pos)<betaMin){ok=false;break;}
        if(ok){a=cand;picked=true;break;}
      }
      if(picked)break;
    }
    // Multi-waypoint patrol circuit (4 walkable points around the campus).
    std::vector<glm::vec3> wps={a};
    for(int w=1;w<4;w++){
      glm::vec3 prev=wps.back();
      glm::vec3 next=prev;
      bool found=false;
      for(int k=0;k<80;k++){
        glm::vec3 cand=randomSpawn(.45f,0.f,wps,2.2f,std::max(info().spawnZ0,prev.z-6.5f),std::min(info().spawnZ1,prev.z+6.5f));
        float d=glm::distance(prev,cand);
        if(d>2.5f&&d<7.0f&&!collidesWithMap(cand,.45f,walls)){next=cand;found=true;break;}
      }
      if(!found){
        glm::vec3 cand=randomSpawn(.45f,0.f,wps,2.0f);
        if(!collidesWithMap(cand,.45f,walls)&&glm::distance(prev,cand)>1.5f)next=cand;
      }
      if(glm::distance(prev,next)>1.0f)wps.push_back(next);
    }
    float spd=std::min(2.4f,1.65f+0.08f*(round-1)+0.05f*(chadsSpawned%3));
    Chad ch;
    ch.pos=a;ch.origin=a;ch.waypoints=wps;
    ch.waypointIdx=(wps.size()>1)?1:0;
    ch.state=ChadState::PATRULHA;
    ch.speed=spd;
    ch.cooldown=graceCooldown;
    ch.redpillCooldown=std::min(3.5f,std::max(2.0f,graceCooldown-0.5f));
    chads.push_back(ch);
    chadsSpawned++;
  }
  // carryCat=true (after a victory) keeps the cat's lives/hydration and advances to phase F+1;
  // otherwise starts fresh at targetPhase (default 1).
  // Every start re-rolls Betinhas, Chads (position and patrol), Churus, puddles and the drone phase. Teodora always starts at the same spot.
  void reset(bool carryCat,int targetPhase=1){
    int keptLife=std::min(MAX_LIFE,life);float keptHydration=clamp(hydration,0.f,MAX_HYDRATION);
    // Previous layout: every reset must move each Betinha/Chad and the drone noticeably.
    std::vector<glm::vec3> prevBetas,prevChads,prevChurus,prevPuddles;
    float prevDrone=drones.empty()?0.2f:drones[0].clock;
    bool hadLayout=!betas.empty();
    for(auto& b:betas)prevBetas.push_back(b.pos);
    for(auto& c:chads)prevChads.push_back(c.pos);
    for(auto& cu:churus)prevChurus.push_back(cu.pos);
    for(auto& pu:puddles)prevPuddles.push_back(pu.pos);
    cat=Cat{};saved=0;contactInvuln=0;dehydrationTimer=0;waterFxTimer=0;time=0;attackCooldown=0;sonicCooldown=0;
    attackVisual=0;damageVisual=0;churuVisual=0;won=lost=fedorDetectado=drinkingWater=false;shots.clear();redpills.clear();particles.clear();
    if(carryCat){life=std::max(1,std::min(MAX_LIFE,keptLife));hydration=keptHydration;round++;}
    else{life=MAX_LIFE;hydration=MAX_HYDRATION;round=std::max(1,targetPhase);}
    // Mapa da fase: troca paredes e o ponto de partida da Teodora.
    mapa=mapaDaFase(round);walls=makeWalls(mapa);cat.pos=info().catSpawn;
    rescueGoal=phaseRescueGoal(round);
    int totalBetas=phaseTotalBetas(round);
    chadsTotal=phaseTotalChads(round);
    chadsMaxActive=phaseMaxActiveChads(round);
    chadsSpawned=0;chadSpawnTimer=3.5f;
    particleSeed=static_cast<unsigned int>(rng());
    // Drones: 1 in phases 1-3, 2 from phase 4 onward, each on its own cubic Bezier curve.
    drones.clear();
    int numDrones=phaseDroneCount(round);
    for(int i=0;i<numDrones;i++){
      Drone d;
      const glm::vec3* c=info().drone[i];
      d.p0=c[0];d.p1=c[1];d.p2=c[2];d.p3=c[3];
      if(i==1)d.speed=.11f;
      if(i==0){
        do d.clock=rand01();
        while(hadLayout&&std::abs(d.clock-std::fmod(prevDrone,1.f))<.15f);
      }else{
        d.clock=std::fmod(drones[0].clock+0.5f,1.f);
      }
      d.update(0);
      drones.push_back(d);
    }
    betas.clear();std::vector<glm::vec3> used;
    float betaSpacing=totalBetas>=5?3.1f:4.f;
    for(int i=0;i<totalBetas;i++){
      std::vector<glm::vec3> avoid=used;if(i<(int)prevBetas.size())avoid.push_back(prevBetas[i]);
      glm::vec3 p=randomSpawn(.5f,7.f,avoid,betaSpacing);used.push_back(p);betas.push_back({p,3,false,0});
      // Varied survivors: each Betinha gets a different model and a random heading.
      betas.back().model=i%Render::BETINHA_MODELS;betas.back().facing=2.f*PI*rand01();
    }
    churus.clear();std::vector<glm::vec3> churuPos;
    const int churuCount=activeBetas();
    for(int i=0;i<churuCount;i++){
      std::vector<glm::vec3> avoid=used;avoid.insert(avoid.end(),churuPos.begin(),churuPos.end());
      if(i<(int)prevChurus.size())avoid.push_back(prevChurus[i]);
      glm::vec3 p=randomSpawn(.45f,3.5f,avoid,2.5f);churuPos.push_back(p);
      churus.push_back({p,2.f*PI*rand01(),2.f*PI*rand01(),false});
    }
    // Water puddles: variable size bounded by a max total area of 1.5% of the walkable map.
    puddles.clear();std::vector<glm::vec3> puddlePos;
    const float maxPuddleArea=MAX_PUDDLE_AREA_FRAC*walkableMapArea(walls);
    constexpr float rMin=0.75f,rMax=1.75f;
    float usedPuddleArea=0.f;
    for(int i=0;i<5;i++){
      float remaining=maxPuddleArea-usedPuddleArea;
      if(remaining<PI*rMin*rMin)break;
      float rCap=std::min(rMax,std::sqrt(remaining/PI));
      float rad=rMin+(rCap-rMin)*rand01();
      std::vector<glm::vec3> avoid=puddlePos;
      if(i<(int)prevPuddles.size())avoid.push_back(prevPuddles[i]);
      glm::vec3 p=randomSpawn(rad,2.5f,avoid,5.5f,info().minZ+2.0f,info().pocaZ1);
      puddlePos.push_back(p);
      puddles.push_back({p,rad,2.f*PI*rand01()});
      usedPuddleArea+=PI*rad*rad;
    }
    chads.clear();
    int initialChads=std::min(chadsMaxActive,chadsTotal);
    for(int i=0;i<initialChads;i++){
      std::vector<glm::vec3> extra;
      if(i<(int)prevChads.size())extra.push_back(prevChads[i]);
      spawnChad(extra,9.f,6.5f);
    }
  }
  void healCat(int amount=1){
    life=std::min(MAX_LIFE,std::max(0,life)+amount);
  }
  void damageCat(bool bypassInvuln=false){
    if((!bypassInvuln&&contactInvuln>0)||ended())return;
    // Always clamp to MAX_LIFE before applying damage so life never exceeds 9.
    life=std::max(0,std::min(MAX_LIFE,life)-1);
    damageVisual=.55f;if(!bypassInvuln)contactInvuln=1.2f;
    cat.triggerDamageScale();
    burst(cat.pos+glm::vec3(0,.8f,0),{.76f,.04f,.05f},ParticleKind::BLOOD);
  }
  void enforceChuruLimit(){
    // Max active Churus on the map cannot exceed the number of Betinhas currently present.
    int limit=activeBetas();
    while(activeChurus()>limit){
      int farthest=-1;float bestDist=-1.f;
      for(size_t i=0;i<churus.size();i++){
        if(!churus[i].active())continue;
        float d=glm::distance(cat.pos,churus[i].pos);
        if(d>bestDist){bestDist=d;farthest=(int)i;}
      }
      if(farthest<0)break;
      churus[farthest].collected=true;
    }
  }
  void burst(glm::vec3 p,glm::vec3 color,ParticleKind kind=ParticleKind::SPARK){
    for(int i=0;i<15;i++){
      particleSeed=particleSeed*1664525u+1013904223u;
      float a=(particleSeed%6283)*.001f;
      particleSeed=particleSeed*1664525u+1013904223u;
      float s=.8f+(particleSeed%2000)*.001f;
      float dur=kind==ParticleKind::SPARK?.46f:.56f;
      particles.push_back({p,{std::sin(a)*s,1.0f+(.23f*i),std::cos(a)*s},color,dur,kind});
    }
  }
  bool ended()const{return won||lost;}
  int activeBetas()const{int n=0;for(auto& b:betas)if(b.alive())n++;return n;}
  int activeChurus()const{int n=0;for(auto& cu:churus)if(cu.active())n++;return n;}
  int deadBetas()const{int n=0;for(auto& b:betas)if(b.hp<=0)n++;return n;}
  int aliveChads()const{int n=0;for(auto& c:chads)if(c.alive())n++;return n;}
  int remainingChads()const{return aliveChads()+std::max(0,chadsTotal-chadsSpawned);}
  bool anyDroneSpotting()const{for(const auto& d:drones)if(d.spotting)return true;return false;}
  bool nearRescue()const{for(auto& b:betas)if(b.alive()&&circlesIntersectXZ(cat.pos,1.5f,b.pos,.4f))return true;return false;}
  void rescue(){
    if(ended())return;
    for(auto& b:betas)if(b.alive()&&circlesIntersectXZ(cat.pos,1.5f,b.pos,.4f)){
      b.saved=true;saved++;cat.triggerActionScale();burst(b.pos+glm::vec3(0,1.5f,0),{.2f,1.f,.56f});
      enforceChuruLimit();
      break;
    }
    if(saved>=rescueGoal)won=true;
  }
  void pawAttack(float yaw){
    if(ended()||attackCooldown>0)return;
    attackCooldown=.43f;attackVisual=.24f;cat.triggerActionScale();
    glm::vec3 front=cg::forward(yaw);
    for(auto& ch:chads){
      if(!ch.alive())continue;
      if(pointInMeleeSectorXZ(cat.pos,front,ch.pos,2.3f,.40f)){
        ch.hp--;burst(ch.pos+glm::vec3(0,1.5f,0),{.72f,.05f,.05f},ParticleKind::BLOOD);break;
      }
    }
  }
  void miau(float yaw,float pitch){
    if(ended()||!fedorDetectado||sonicCooldown>0)return;
    sonicCooldown=.62f;attackVisual=.22f;cat.triggerActionScale();
    glm::vec3 d=cg::forward(yaw,pitch);
    shots.push_back({cat.pos+glm::vec3(0,.78f,0)+d*.52f,d*17.f,1.8f});
  }
  void update(float dt,glm::vec3 move,bool sprint,float yaw){
    time+=dt;attackCooldown=std::max(0.f,attackCooldown-dt);
    sonicCooldown=std::max(0.f,sonicCooldown-dt);
    attackVisual=std::max(0.f,attackVisual-dt);
    damageVisual=std::max(0.f,damageVisual-dt);
    churuVisual=std::max(0.f,churuVisual-dt);
    contactInvuln=std::max(0.f,contactInvuln-dt);
    life=std::min(MAX_LIFE,life);
    if(ended()){fedorDetectado=false;for(auto& d:drones)d.spotting=false;drinkingWater=false;return;}
    waterFxTimer=std::max(0.f,waterFxTimer-dt);
    fedorDetectado=false;
    for(const auto& ch:chads){
      if(!ch.alive())continue;
      if(circlesIntersectXZ(cat.pos,0.f,ch.pos,5.0f)){fedorDetectado=true;break;}
    }
    cat.alert=fedorDetectado;
    cat.swipe=clamp(attackVisual/.24f,0.f,1.f);
    const bool isMoving=glm::length(move)>.01f;
    // While dehydrated (hydration == 0%), sprinting is blocked due to fatigue.
    const bool isSprinting=isMoving && sprint && hydration>0.f;
    if(isMoving){
       move=glm::normalize(move);float speed=isSprinting?6.2f:3.75f;
       cat.pos=slideAgainstWalls(cat.pos,move*speed*dt,.35f,walls);
       cat.updateAnimation(speed,dt);
    }else cat.updateAnimation(0,dt);
    // Water puddles: standing/walking over a puddle refills hydration at +20%/s up to 100%.
    drinkingWater=false;
    for(const auto& pu:puddles){
      if(circlesIntersectXZ(cat.pos,.35f,pu.pos,pu.radius)){drinkingWater=true;break;}
    }
    if(drinkingWater){
      float prevHyd=hydration;
      hydration=std::min(MAX_HYDRATION,hydration+20.f*dt);
      if(hydration>prevHyd&&waterFxTimer<=0.f){
        waterFxTimer=.28f;
        burst(cat.pos+glm::vec3(0,.35f,0),{.24f,.78f,1.f},ParticleKind::WATER);
      }
    }else{
      // Hydration drains over time: 0.5%/s idle, 1.5%/s walking, 3.0%/s sprinting.
      float drainRate=isSprinting?3.0f:(isMoving?1.5f:0.5f);
      hydration=std::max(0.f,hydration-drainRate*dt);
    }
    // Dehydration consequence: at 0% hydration, Teodora loses 1 life every 8 seconds until she drinks.
    if(hydration<=0.f && !drinkingWater){
      dehydrationTimer+=dt;
      while(dehydrationTimer>=DEHYDRATION_DAMAGE_INTERVAL && !ended()){
        dehydrationTimer-=DEHYDRATION_DAMAGE_INTERVAL;
        damageCat(true);
        if(life<=0)lost=true;
      }
    }else{
      dehydrationTimer=0.f;
    }
    // Solid entity collisions: Teodora cannot walk through Chads (loses 1 life on contact) or Betinhas.
    for(const auto& ch:chads){
      if(!ch.alive())continue;
      bool hit=false;
      glm::vec3 pushed=resolveCircleCircleXZ(cat.pos,.35f,ch.pos,.48f,&hit);
      if(hit){
        if(!collidesWithMap(pushed,.35f,walls))cat.pos=pushed;
        damageCat();
      }
    }
    // Solid Teodora x Betinha collision: cannot enter Betinha, and physical contact rescues her (SPEC + E).
    for(auto& b:betas){
      if(!b.alive())continue;
      bool hit=false;
      glm::vec3 pushed=resolveCircleCircleXZ(cat.pos,.35f,b.pos,.42f,&hit);
      if(hit){
        if(!collidesWithMap(pushed,.35f,walls))cat.pos=pushed;
        b.saved=true;saved++;cat.triggerActionScale();burst(b.pos+glm::vec3(0,1.5f,0),{.2f,1.f,.56f});
        enforceChuruLimit();
        if(saved>=rescueGoal)won=true;
      }
    }
    // Churus: continuous rotation (dt) and collection on contact (+1 life, capped at MAX_LIFE=9).
    for(auto& cu:churus){
      if(!cu.active())continue;
      cu.update(dt);
      if(circlesIntersectXZ(cat.pos,.35f,cu.pos,.45f)){
        cu.collected=true;
        healCat(1);
        churuVisual=1.4f;
        cat.triggerActionScale();
        burst(cu.pos+glm::vec3(0,.5f,0),{1.f,.86f,.24f});
      }
    }
    cat.yaw=yaw;
    for(auto& d:drones){
      d.update(dt);
      d.spotting=droneSeesTarget(d.pos,cat.pos,2.55f,walls);
      if(d.spotting && d.spotCooldown<=0){
        damageCat();
        d.spotCooldown=2.2f;
      }
    }
    // Controlled Chad reinforcement spawning respecting C(F), Cmax(F), and spawn interval.
    if(aliveChads()<chadsMaxActive && chadsSpawned<chadsTotal){
      chadSpawnTimer-=dt;
      if(chadSpawnTimer<=0.f){
        spawnChad({},7.f,2.0f);
        chadSpawnTimer=3.5f;
      }
    }
    for(auto& b:betas)b.alert=std::max(0.f,b.alert-dt);
    // Chad explicit FSM (PATRULHA -> PERSEGUICAO -> ATAQUE) with multi-waypoint patrol & obstacle avoidance.
    constexpr float BETA_DETECT_RANGE=6.8f, BETA_LOSE_RANGE=8.5f;
    constexpr float CAT_DETECT_RANGE=6.5f,  CAT_LOSE_RANGE=9.5f;
    constexpr float MELEE_ENTER_RANGE=1.35f, MELEE_EXIT_RANGE=1.55f;
    constexpr float REDPILL_MIN_RANGE=1.6f, REDPILL_MAX_RANGE=9.5f;
    constexpr float BETA_ATTACK_COOLDOWN=3.2f;
    auto moveChadToward=[&](Chad& ch,const glm::vec3& goal,float moveSpeed)->bool{
      glm::vec3 delta=goal-ch.pos;delta.y=0.f;
      float dst=glm::length(delta);
      if(dst<.001f)return false;
      glm::vec3 dir=delta/dst;
      float stepLen=moveSpeed*dt;
      glm::vec3 old=ch.pos;
      if(ch.avoidTimer>0.f){
        ch.avoidTimer=std::max(0.f,ch.avoidTimer-dt);
        // Keep detouring smoothly along the obstacle until forward path toward target clears.
        if(collidesWithMap(ch.pos+dir*.65f,.40f,walls))ch.avoidTimer=std::max(ch.avoidTimer,.22f);
        ch.pos=slideAgainstWalls(ch.pos,ch.avoidDir*stepLen,.40f,walls);
        float moved=glm::length(glm::vec2(ch.pos.x-old.x,ch.pos.z-old.z));
        if(moved<stepLen*.20f){
          // Detour direction hit another wall: flip detour side.
          ch.avoidDir=-ch.avoidDir;
          ch.pos=slideAgainstWalls(old,ch.avoidDir*stepLen,.40f,walls);
          moved=glm::length(glm::vec2(ch.pos.x-old.x,ch.pos.z-old.z));
        }
        if(moved>1e-4f){
          glm::vec3 actual=ch.pos-old;
          ch.heading=std::atan2(-actual.x,-actual.z);
          ch.phase+=dt*5.3f;
          ch.stuckTimer=0.f;
          return true;
        }
        ch.stuckTimer+=dt;
        return false;
      }
      ch.pos=slideAgainstWalls(ch.pos,dir*stepLen,.40f,walls);
      glm::vec3 actual=ch.pos-old;actual.y=0.f;
      float forwardProg=glm::dot(actual,dir);
      if(forwardProg<stepLen*.20f){
        // Forward progress blocked by a barricade/pillar: choose tangent detour direction.
        glm::vec3 left{-dir.z,0.f,dir.x};
        glm::vec3 right{dir.z,0.f,-dir.x};
        bool leftFree=!collidesWithMap(old+left*.85f,.40f,walls);
        bool rightFree=!collidesWithMap(old+right*.85f,.40f,walls);
        if(leftFree&&!rightFree)ch.avoidDir=left;
        else if(rightFree&&!leftFree)ch.avoidDir=right;
        else ch.avoidDir=(left.x*(-old.x)>=0.f)?left:right; // steer toward open corridor center
        ch.avoidTimer=.45f;
        ch.pos=slideAgainstWalls(old,ch.avoidDir*stepLen,.40f,walls);
        actual=ch.pos-old;actual.y=0.f;
      }
      float moved=glm::length(actual);
      if(moved>1e-4f){
        ch.heading=std::atan2(-actual.x,-actual.z);
        ch.phase+=dt*5.3f;
        ch.stuckTimer=0.f;
        return true;
      }
      ch.stuckTimer+=dt;
      return false;
    };
    for(auto& ch:chads){
      if(!ch.alive())continue;
      ch.cooldown=std::max(0.f,ch.cooldown-dt);
      ch.redpillCooldown=std::max(0.f,ch.redpillCooldown-dt);
      ch.attackPoseTimer=std::max(0.f,ch.attackPoseTimer-dt);

      // 1) Perception: evaluate Betinhas (requiring line of sight for initial detection) and Teodora with hysteresis.
      float betaRange=(ch.targetBeta>=0)?BETA_LOSE_RANGE:BETA_DETECT_RANGE;
      float bestBetaDist=1e9f;int bestBeta=-1;
      for(size_t k=0;k<betas.size();k++){
        if(!betas[k].alive())continue;
        float dist=glm::length(glm::vec2(ch.pos.x-betas[k].pos.x,ch.pos.z-betas[k].pos.z));
        if(dist>=betaRange || dist>=bestBetaDist)continue;
        bool alreadyTracking=(ch.targetBeta==(int)k);
        if(!alreadyTracking && !hasLineOfSightXZ(ch.pos,betas[k].pos,walls))continue;
        bestBetaDist=dist;bestBeta=(int)k;
      }
      float catRange=ch.targetingCat?CAT_LOSE_RANGE:CAT_DETECT_RANGE;
      float distPlayer=glm::length(glm::vec2(ch.pos.x-cat.pos.x,ch.pos.z-cat.pos.z));
      bool seesCat=(distPlayer<catRange);
      bool hasTarget=false;
      glm::vec3 targetPos=ch.pos;
      float distToTarget=1e9f;
      if(seesCat && (bestBeta<0 || distPlayer<bestBetaDist*1.15f)){
        ch.targetingCat=true;ch.targetBeta=-1;
        hasTarget=true;targetPos=cat.pos;distToTarget=distPlayer;
      }else if(bestBeta>=0){
        ch.targetingCat=false;ch.targetBeta=bestBeta;
        hasTarget=true;targetPos=betas[bestBeta].pos;distToTarget=bestBetaDist;
      }else{
        ch.targetingCat=false;ch.targetBeta=-1;
      }

      // 2) Explicit FSM transitions: PATRULHA <-> PERSEGUICAO <-> ATAQUE.
      if(!hasTarget){
        if(ch.state!=ChadState::PATRULHA){
          ch.state=ChadState::PATRULHA;
          ch.attackPoseTimer=0.f;
          // Resume patrol from the nearest waypoint.
          if(!ch.waypoints.empty()){
            int nearest=0;float bestD=1e9f;
            for(size_t w=0;w<ch.waypoints.size();w++){
              float d=glm::distance(ch.pos,ch.waypoints[w]);
              if(d<bestD){bestD=d;nearest=(int)w;}
            }
            ch.waypointIdx=nearest;
          }
        }
      }else{
        float meleeThresh=(ch.state==ChadState::ATAQUE)?MELEE_EXIT_RANGE:MELEE_ENTER_RANGE;
        bool canRedpill=ch.targetingCat && distToTarget>REDPILL_MIN_RANGE && distToTarget<=REDPILL_MAX_RANGE && ch.redpillCooldown<=0.f;
        bool inAttackRange=(distToTarget<=meleeThresh) || canRedpill || (ch.state==ChadState::ATAQUE && ch.attackPoseTimer>0.f);
        switch(ch.state){
          case ChadState::PATRULHA:
            ch.state=inAttackRange?ChadState::ATAQUE:ChadState::PERSEGUICAO;
            break;
          case ChadState::PERSEGUICAO:
            if(inAttackRange)ch.state=ChadState::ATAQUE;
            break;
          case ChadState::ATAQUE:
            if(!inAttackRange)ch.state=ChadState::PERSEGUICAO;
            break;
        }
      }

      // 3) Explicit FSM state execution.
      switch(ch.state){
        case ChadState::PATRULHA:
          if(!ch.waypoints.empty()){
            ch.waypointIdx=ch.waypointIdx%(int)ch.waypoints.size();
            glm::vec3 wp=ch.waypoints[ch.waypointIdx];
            float wpDist=glm::length(glm::vec2(wp.x-ch.pos.x,wp.z-ch.pos.z));
            if(wpDist<.45f || ch.stuckTimer>2.2f){
              ch.waypointIdx=(ch.waypointIdx+1)%(int)ch.waypoints.size();
              ch.stuckTimer=0.f;ch.avoidTimer=0.f;
              wp=ch.waypoints[ch.waypointIdx];
            }
            moveChadToward(ch,wp,ch.speed*.85f);
          }
          break;
        case ChadState::PERSEGUICAO:
          moveChadToward(ch,targetPos,ch.speed);
          break;
        case ChadState::ATAQUE: {
          glm::vec3 face=targetPos-ch.pos;face.y=0.f;
          if(glm::length(face)>.01f)ch.heading=std::atan2(-face.x,-face.z);
          if(!ch.targetingCat && ch.targetBeta>=0 && betas[ch.targetBeta].alive()){
            if(ch.cooldown<=0.f){
              ch.cooldown=BETA_ATTACK_COOLDOWN;
              betas[ch.targetBeta].hp--;betas[ch.targetBeta].alert=1.f;
              burst(betas[ch.targetBeta].pos+glm::vec3(0,1.f,0),{.76f,.04f,.05f},ParticleKind::BLOOD);
              if(!betas[ch.targetBeta].alive())enforceChuruLimit();
            }
          }else if(ch.targetingCat){
            if(distToTarget<=MELEE_EXIT_RANGE){
              if(ch.cooldown<=0.f && circlesIntersectXZ(ch.pos,1.15f,cat.pos,.35f)){
                ch.cooldown=2.0f;
                damageCat();
              }
            }else if(distToTarget>REDPILL_MIN_RANGE && distToTarget<=REDPILL_MAX_RANGE && ch.redpillCooldown<=0.f){
              glm::vec3 origin=ch.pos+glm::vec3(0,1.35f,0);
              glm::vec3 aim=(cat.pos+glm::vec3(0,.45f,0))-origin;
              if(glm::length(aim)>.01f){
                redpills.push_back({origin,glm::normalize(aim)*9.5f,2.6f,0.f});
                ch.redpillCooldown=2.8f;
                ch.attackPoseTimer=.25f;
              }
            }
          }
          break;
        }
      }

      // Keep Chads from overlapping Teodora or Betinhas.
      bool hitCat=false;
      glm::vec3 pushedC=resolveCircleCircleXZ(ch.pos,.48f,cat.pos,.35f,&hitCat);
      if(hitCat){
        if(!collidesWithMap(pushedC,.40f,walls))ch.pos=pushedC;
        damageCat();
      }
      for(const auto& b:betas){
        if(!b.alive())continue;
        bool hitB=false;
        glm::vec3 pushedB=resolveCircleCircleXZ(ch.pos,.48f,b.pos,.42f,&hitB);
        if(hitB && !collidesWithMap(pushedB,.40f,walls))ch.pos=pushedB;
      }
    }
    for(auto& shot:shots){
      if(shot.life<=0)continue;
      shot.pos+=shot.velocity*dt;shot.life-=dt;
      if(collidesWithMap(shot.pos,.15f,walls)){burst(shot.pos,{.45f,.72f,1.f});shot.life=0;continue;}
      for(auto& ch:chads)if(ch.alive()){
        glm::vec3 target=ch.pos+glm::vec3(0,1.35f,0);
        if(spheresIntersect(shot.pos,.20f,target,.75f)){
          ch.hp--;burst(shot.pos,{.74f,.05f,.06f},ParticleKind::BLOOD);shot.life=0;break;
        }
      }
    }
    shots.erase(std::remove_if(shots.begin(),shots.end(),[](const Projectile& p){return p.life<=0;}),shots.end());
    // Redpills: never collide with walls (SPEC); hitting Teodora deals 1 life of damage.
    for(auto& rp:redpills){
      if(rp.life<=0)continue;
      rp.update(dt);
      glm::vec3 catCenter=cat.pos+glm::vec3(0,.45f,0);
      if(spheresIntersect(rp.pos,.24f,catCenter,.48f)){
        damageCat();
        burst(rp.pos,{.80f,.03f,.04f},ParticleKind::BLOOD);
        rp.life=0;
      }
    }
    redpills.erase(std::remove_if(redpills.begin(),redpills.end(),[](const Redpill& r){return r.life<=0;}),redpills.end());
    for(auto& p:particles){p.pos+=p.vel*dt;p.vel.y-=7.f*dt;p.life-=dt;}
    particles.erase(std::remove_if(particles.begin(),particles.end(),[](const Particle& p){return p.life<=0;}),particles.end());
    int allowedLosses=std::max(1,(int)betas.size()-rescueGoal);
    if(deadBetas()>allowedLosses||life<=0)lost=true;
    if(saved>=rescueGoal)won=true;
  }
  void draw(const Render& r,bool withSky=true)const{
    drawEnvironment(r,time,mapa,withSky);
    for(auto& pu:puddles)pu.draw(r,time);
    for(const auto& d:drones)d.draw(r,time);
    for(auto& b:betas)b.draw(r,time);
    for(auto& cu:churus)cu.draw(r,time);
    for(auto& ch:chads)ch.draw(r,time);
    for(auto& s:shots)r.ball(glm::mat4(1),s.pos,{.20f,.20f,.20f},{.47f,.76f,1.f});
    for(auto& rp:redpills)rp.draw(r);
    for(auto& p:particles){
      if(p.kind==ParticleKind::SPARK){
        r.ball(glm::mat4(1),p.pos,{.07f,.07f,.07f},p.color);
      }else if(p.kind==ParticleKind::BLOOD){
        Render::MaterialScope bloodMat(r,mat::VERNIZ);
        r.drop(p.pos,p.vel,{.10f,.16f,.10f},p.color);
      }
    }
  }
  void drawTranslucent(const Render& r)const{
    for(const auto& d:drones)d.drawShadow(r);
    for(auto& ch:chads)ch.drawAura(r,time);
    bool anyWater=false;
    for(const auto& p:particles)if(p.kind==ParticleKind::WATER){anyWater=true;break;}
    if(anyWater){
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
      glDepthMask(GL_FALSE);
      Render::MaterialScope waterMat(r,mat::AGUA);
      for(const auto& p:particles){
        if(p.kind!=ParticleKind::WATER)continue;
        glUniform1f(r.uAlpha,clamp(p.life/.56f,0.f,1.f)*.72f);
        r.drop(p.pos,p.vel,{.11f,.17f,.11f},p.color);
      }
      glUniform1f(r.uAlpha,1.f);
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
    }
  }
};

struct Input {
  std::array<bool,GLFW_KEY_LAST+1> keys{};
  bool fps=true,mouseCaptured=true,firstMouse=true,attack=false,sonic=false,rescue=false,minimapZoom=false;
  float yaw=0,pitch=0,orbitYaw=0,orbitPitch=.17f,orbitDist=3.7f;
  double lastX=0,lastY=0;
  Game game;
};
void key_cb(GLFWwindow* w,int k,int,int action,int){
  auto* s=static_cast<Input*>(glfwGetWindowUserPointer(w));
  if(k>=0&&k<=GLFW_KEY_LAST)s->keys[k]=action!=GLFW_RELEASE;
  if(action!=GLFW_PRESS)return;
  if(k==GLFW_KEY_TAB){
    s->fps=!s->fps;s->firstMouse=true;
    if(s->fps){s->yaw=s->game.cat.yaw;s->pitch=0;}
    else s->orbitYaw=s->yaw;
  }
  // M: alterna o minimapa ortografico entre visao geral da arena INF e zoom centrado na Teodora.
  if(k==GLFW_KEY_M)s->minimapZoom=!s->minimapZoom;
  // R: after a victory, next round keeps the cat's lives; otherwise a full restart.
  if(k==GLFW_KEY_R){s->game.reset(s->game.won);s->yaw=s->orbitYaw=0;s->pitch=0;}
  if(k==GLFW_KEY_E)s->rescue=true;
  if(k==GLFW_KEY_ESCAPE){
    s->mouseCaptured=!s->mouseCaptured;s->firstMouse=true;
    glfwSetInputMode(w,GLFW_CURSOR,s->mouseCaptured?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);
  }
  if(k==GLFW_KEY_Q)glfwSetWindowShouldClose(w,GL_TRUE);
}
void mouse_cb(GLFWwindow* w,double x,double y){
 auto* s=static_cast<Input*>(glfwGetWindowUserPointer(w));
 if(!s->mouseCaptured){s->lastX=x;s->lastY=y;return;}
 if(s->firstMouse){s->lastX=x;s->lastY=y;s->firstMouse=false;return;}
 float dx=static_cast<float>(x-s->lastX),dy=static_cast<float>(y-s->lastY);
 s->lastX=x;s->lastY=y;
 if(s->fps){s->yaw-=dx*.0028f;s->pitch=clamp(s->pitch-dy*.0024f,-.85f,.85f);}
 else {s->orbitYaw-=dx*.0035f;s->orbitPitch=clamp(s->orbitPitch-dy*.003f,-.50f,.95f);}
}
void button_cb(GLFWwindow* w,int button,int action,int){
 auto* s=static_cast<Input*>(glfwGetWindowUserPointer(w));
 if(action!=GLFW_PRESS)return;
 if(!s->mouseCaptured){s->mouseCaptured=true;s->firstMouse=true;glfwSetInputMode(w,GLFW_CURSOR,GLFW_CURSOR_DISABLED);return;}
 if(button==GLFW_MOUSE_BUTTON_LEFT)s->attack=true;
 if(button==GLFW_MOUSE_BUTTON_RIGHT)s->sonic=true;
}
void scroll_cb(GLFWwindow* w,double,double dy){
 auto* s=static_cast<Input*>(glfwGetWindowUserPointer(w));
 if(!s->fps)s->orbitDist=clamp(s->orbitDist-static_cast<float>(dy)*.35f,2.4f,6.5f);
}

struct PixelFramebuffer {
 GLuint framebuffer=0,color=0,depth=0;
 bool init(){
   glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
   glGenTextures(1,&color);glBindTexture(GL_TEXTURE_2D,color);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,Overlay::W,Overlay::H,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
   glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);
   glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,Overlay::W,Overlay::H);
   glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
   bool ok=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
   glBindFramebuffer(GL_FRAMEBUFFER,0);return ok;
 }
 void destroy(){if(depth)glDeleteRenderbuffers(1,&depth);if(color)glDeleteTextures(1,&color);if(framebuffer)glDeleteFramebuffers(1,&framebuffer);}
};

// Viewmodel 2D para o modo FPS: topo da cabeca/orelhas acima do retrato TEO,
// garras afiadas expostas nas laterais durante o modo de ataque (Aura Chad / fedorDetectado)
// e pata em golpe durante attackVisual > 0 (patada sempre clicavel).
void drawFirstPersonCat(Overlay& o,const Cat& cat,float attackVisual,bool attackMode,float time){
    constexpr float hudTop=293.f;
    float bob=1.1f*std::sin(cat.walkPhase*2.f)*cat.motion;

    // As orelhas sao pequenas (aprox. 24 px) e ficam coladas ao HUD.
    o.tri(288,hudTop,296,267+bob,311,hudTop,.69f,.27f,.07f);
    o.tri(292,hudTop-4,297,275+bob,304,hudTop-4,.95f,.55f,.37f);
    o.tri(329,hudTop,344,267+bob,352,hudTop,.69f,.27f,.07f);
    o.tri(336,hudTop-4,343,275+bob,348,hudTop-4,.95f,.55f,.37f);

    // Pequena faixa curva do couro cabeludo. O restante fica escondido pelo HUD.
    o.tri(299,285+bob,320,277+bob,340,285+bob,.88f,.35f,.085f);
    o.rect(299,285+bob,42,hudTop-(285+bob),.82f,.30f,.065f);
    o.rect(309,286+bob,22,2,.98f,.45f,.11f,.65f);

    // Modo de ataque (dentro da Aura Chad): expoe as duas patas com unhas afiadas nas laterais.
    if(attackMode){
        float pulse=1.6f*std::sin(time*5.5f)+bob;
        auto drawReadyPaw=[&](float px,float py,float dir){
            // Base da pata laranja e dedos creme
            o.rect(px,py+18,62,hudTop-(py+18),.89f,.36f,.08f);
            o.rect(px+4,py+10,16,14,1.f,.68f,.36f);
            o.rect(px+23,py+6,16,16,1.f,.68f,.36f);
            o.rect(px+42,py+10,16,14,1.f,.68f,.36f);
            // 3 unhas/garras brancas afiadas apontando para cima/centro
            const float toeX[3]={px+12.f,px+31.f,px+50.f};
            const float toeY[3]={py+10.f,py+6.f,py+10.f};
            for(int i=0;i<3;i++){
                float tx=toeX[i], ty=toeY[i];
                // Contorno escuro fino + garra branca brilhante
                o.tri(tx-5.f,ty+1.f, tx+5.f,ty+1.f, tx+dir*5.f,ty-22.f,.18f,.16f,.16f);
                o.tri(tx-3.5f,ty+1.f, tx+3.5f,ty+1.f, tx+dir*4.f,ty-19.f,.97f,.98f,1.f);
            }
        };
        drawReadyPaw(118.f,248.f+pulse,1.f);
        drawReadyPaw(460.f,248.f-pulse,-1.f);
    }

    // Patada (sempre clicavel): entra no quadro durante a animacao de ataque, com unhas afiadas.
    if(attackVisual>0){
        float f=clamp(attackVisual/.24f,0.f,1.f);
        float px=288.f-f*37.f, py=208.f+f*16.f;
        o.rect(px,py,68,49,.91f,.38f,.09f);
        o.rect(px+1,py-6,18,16,1.f,.66f,.32f);
        o.rect(px+24,py-11,18,20,1.f,.66f,.32f);
        o.rect(px+49,py-4,16,16,1.f,.66f,.32f);
        float clawLen=attackMode?26.f:18.f;
        const float cx[3]={px+10.f,px+33.f,px+57.f};
        const float cy[3]={py-6.f,py-11.f,py-4.f};
        for(int i=0;i<3;i++){
            o.tri(cx[i]-5.f,cy[i]+1.f, cx[i]+5.f,cy[i]+1.f, cx[i]-4.f,cy[i]-clawLen-2.f,.16f,.14f,.14f);
            o.tri(cx[i]-3.5f,cy[i]+1.f, cx[i]+3.5f,cy[i]+1.f, cx[i]-3.f,cy[i]-clawLen,.98f,.99f,1.f);
        }
    }
}

// Funcionalidade extra obrigatoria (P2 #36): 3a camera com projecao ortografica top-down
// renderizada em viewport secundario no canto superior esquerdo da tela.
struct MinimapView {
  static constexpr int X=10, Y=30, W=112, H=120;
  float centerX=0.f, centerZ=-2.0f, halfW=23.5f, halfH=25.0f;
  glm::vec3 eye()const{return {centerX,34.f,centerZ};}
  glm::vec3 focus()const{return {centerX,0.f,centerZ};}
  glm::mat4 viewMatrix()const{return cg::viewUp(eye(),focus(),{0,0,-1.f});}
  glm::mat4 projMatrix()const{return cg::ortho(-halfW,halfW,-halfH,halfH,1.f,60.f);}
  bool project(glm::vec3 world,float& outX,float& outY)const{
    glm::vec4 clip=projMatrix()*viewMatrix()*glm::vec4(world,1.f);
    if(std::abs(clip.w)<1e-5f)return false;
    float ndcX=clip.x/clip.w, ndcY=clip.y/clip.w;
    if(ndcX<-1.f||ndcX>1.f||ndcY<-1.f||ndcY>1.f)return false;
    outX=X+(ndcX*.5f+.5f)*W;
    outY=Y+(1.f-(ndcY*.5f+.5f))*H;
    return true;
  }
};
MinimapView makeMinimapView(const Game& g,bool zoomed){
  MinimapView mv;
  if(zoomed){
    mv.centerX=g.cat.pos.x;
    mv.centerZ=g.cat.pos.z;
    mv.halfW=11.5f;
    mv.halfH=12.3f;
  }else{
    // Mapa inteiro na janela, sem distorcer: meia-altura pelo lado que mais limita e meia-largura
    // na proporcao W/H do viewport.
    const MapaInfo& m=g.info();
    mv.centerX=0.5f*(m.minX+m.maxX);
    mv.centerZ=0.5f*(m.minZ+m.maxZ);
    mv.halfH=std::max(0.5f*(m.maxZ-m.minZ),0.5f*(m.maxX-m.minX)*MinimapView::H/MinimapView::W)+1.5f;
    mv.halfW=mv.halfH*MinimapView::W/MinimapView::H;
  }
  return mv;
}
void drawMinimap3D(Render& r,const Game& g,const MinimapView& mv){
  const int vpX=MinimapView::X;
  const int vpY=Overlay::H-(MinimapView::Y+MinimapView::H);
  const int vpW=MinimapView::W, vpH=MinimapView::H;
  glEnable(GL_SCISSOR_TEST);
  glScissor(vpX,vpY,vpW,vpH);
  glViewport(vpX,vpY,vpW,vpH);
  glClearColor(.07f,.055f,.055f,1.f);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  r.begin(mv.viewMatrix(),mv.projMatrix(),mv.eye());
  g.draw(r,false);
  // Sempre desenha a Teodora no minimapa top-down (mesmo quando a camera principal esta em FPS).
  g.cat.draw(r,g.time);
  g.drawTranslucent(r);
  glDisable(GL_SCISSOR_TEST);
  glViewport(0,0,Overlay::W,Overlay::H);
}
void drawMinimapOverlay(Overlay& o,const Input& state,const MinimapView& mv){
  const Game& g=state.game;
  const float x=(float)MinimapView::X, y=(float)MinimapView::Y;
  const float w=(float)MinimapView::W, h=(float)MinimapView::H;
  // Moldura metalica estilo DOOM ao redor do viewport ortografico.
  o.rect(x-3,y-3,w+6,3,.48f,.44f,.36f);
  o.rect(x-3,y+h,w+6,3,.48f,.44f,.36f);
  o.rect(x-3,y,3,h,.48f,.44f,.36f);
  o.rect(x+w,y,3,h,.48f,.44f,.36f);
  o.rect(x-1,y-1,w+2,1,.08f,.08f,.09f);
  o.rect(x-1,y+h,w+2,1,.08f,.08f,.09f);
  o.rect(x-1,y,1,h,.08f,.08f,.09f);
  o.rect(x+w,y,1,h,.08f,.08f,.09f);
  // Marcador de Norte (N) no topo e legenda do modo abaixo da moldura.
  o.rect(x+w*.5f-5,y-5,10,9,.14f,.12f,.12f,.95f);
  o.text(x+w*.5f-2,y-4,"N",1,.98f,.78f,.35f);
  o.rect(x-3,y+h+3,w+6,11,.10f,.09f,.10f,.85f);
  o.text(x+1,y+h+5,state.minimapZoom?"INF ZOOM [M]":"INF MAPA [M]",1,.86f,.76f,.58f);

  float px=0,py=0;
  // Churus (pontos dourados).
  for(const auto& cu:g.churus){
    if(cu.active()&&mv.project(cu.pos,px,py))o.rect(px-1.5f,py-1.5f,3,3,1.f,.85f,.22f);
  }
  // Betinhas (pontos ciano/verde; piscam vermelho quando sob ataque).
  for(const auto& b:g.betas){
    if(!b.alive()||!mv.project(b.pos,px,py))continue;
    bool flash=(b.alert>0.f && std::sin(g.time*16.f)>0.f);
    o.rect(px-2.5f,py-2.5f,5,5,.08f,.08f,.08f);
    o.rect(px-1.8f,py-1.8f,3.6f,3.6f,flash?1.f:.20f,flash?.16f:1.f,flash?.14f:.62f);
  }
  // Chads (pontos vermelhos vivos).
  for(const auto& ch:g.chads){
    if(!ch.alive()||!mv.project(ch.pos,px,py))continue;
    o.rect(px-2.5f,py-2.5f,5,5,.08f,.06f,.06f);
    o.rect(px-1.8f,py-1.8f,3.6f,3.6f,1.f,.18f,.14f);
  }
  // Drones (losangos ambar/vermelho).
  for(const auto& d:g.drones){
    if(!mv.project(d.pos,px,py))continue;
    float rCol=d.spotting?1.f:.98f, gCol=d.spotting?.15f:.76f, bCol=.16f;
    o.tri(px,py-3.5f,px+3.5f,py,px,py+3.5f,rCol,gCol,bCol);
    o.tri(px,py-3.5f,px,py+3.5f,px-3.5f,py,rCol,gCol,bCol);
  }
  // Teodora: seta direcional laranja/branca acompanhando o yaw real da gata/camera.
  if(mv.project(g.cat.pos,px,py)){
    float yaw=state.fps?state.yaw:g.cat.yaw;
    glm::vec3 fw=cg::forward(yaw);
    float fx=fw.x, fy=fw.z; // +X direita, +Z baixo no minimapa orientado ao Norte (-Z)
    float rx=-fy, ry=fx;
    // Contorno escuro + seta brilhante.
    o.tri(px+fx*7.2f,py+fy*7.2f, px-fx*4.6f+rx*4.6f,py-fy*4.6f+ry*4.6f, px-fx*4.6f-rx*4.6f,py-fy*4.6f-ry*4.6f,.06f,.05f,.05f);
    o.tri(px+fx*5.6f,py+fy*5.6f, px-fx*3.4f+rx*3.4f,py-fy*3.4f+ry*3.4f, px-fx*3.4f-rx*3.4f,py-fy*3.4f-ry*3.4f,1.f,.64f,.18f);
    o.rect(px-1.2f,py-1.2f,2.4f,2.4f,1.f,.96f,.86f);
  }
}

void drawHUD(Overlay& o,const Input& state,const MinimapView& mv){
 const Game& g=state.game;
 o.clear();
 // Main viewport letterbox and compact feline silhouette above the HUD portrait.
 o.rect(0,0,640,4,.10f,.09f,.09f);
 o.rect(0,284,640,9,.08f,.09f,.10f);
 o.rect(0,3,640,2,.65f,.29f,.12f);
 o.text(12,13,"UFRGS // FASE "+std::to_string(g.round)+" // "+g.info().nome,2,.95f,.62f,.32f);
 o.text(508,13,state.fps?"CAT EYE":"CAT CHASE",2,.82f,.90f,.79f);
 drawMinimapOverlay(o,state,mv);
 if(state.fps)drawFirstPersonCat(o,g.cat,g.attackVisual,g.fedorDetectado&&!g.ended(),g.time);
 // Crosshair.
 o.rect(319,140,2,12,.97f,.87f,.65f);
 o.rect(314,145,12,2,.97f,.87f,.65f);
 // Chunky Doom-like HUD, divided into bolted metal panels.
 o.rect(0,293,640,67,.12f,.12f,.13f);
 o.rect(0,294,640,5,.48f,.45f,.37f);
 o.rect(4,301,632,55,.24f,.23f,.22f);
 for(int x:{126,253,384,513})o.rect(x,300,3,56,.08f,.09f,.10f);
 for(int x:{8,124,250,380,510,627}){
   o.rect(x,302,4,4,.58f,.57f,.51f);o.rect(x+1,303,2,2,.14f,.14f,.15f);
 }
 int shownLife=std::max(0,std::min(Game::MAX_LIFE,g.life));
 o.text(10,306,"VIDAS",1,.73f,.71f,.64f);
 o.text(10,320,std::to_string(shownLife),3,1.f,.39f,.28f);
 o.text(30,331,"/9",1,.80f,.72f,.62f);
 // Barra de hidratacao da Teodora (funcionalidade extra obrigatoria do SPEC).
 float hydClamped=clamp(g.hydration,0.f,Game::MAX_HYDRATION);
 float hydFrac=hydClamped/Game::MAX_HYDRATION;
 o.text(54,306,"AGUA "+std::to_string((int)std::round(hydClamped))+"%",1,.56f,.85f,.98f);
 o.rect(54,320,66,18,.10f,.11f,.13f);
 o.rect(56,322,62,14,.16f,.18f,.22f);
 float hr=hydFrac<.25f?.95f:(hydFrac<.50f?.95f:.20f);
 float hg=hydFrac<.25f?.25f:(hydFrac<.50f?.78f:.72f);
 float hb=hydFrac<.25f?.22f:(hydFrac<.50f?.20f:.98f);
 o.rect(56,322,62.f*hydFrac,14,hr,hg,hb);
 o.text(143,306,"BETINHAS",2,.80f,.77f,.70f);
 o.text(160,325,std::to_string(g.saved)+"/"+std::to_string(g.rescueGoal),3,.98f,.83f,.31f);
 // Pixel-art cat portrait in the center, changing expression on damage and Aura Chad attack mode.
 o.rect(273,301,92,55,.12f,.11f,.12f);
 bool atkMode=g.fedorDetectado&&!g.ended();
 float rr=g.damageVisual>0?.94f:.96f,gg=g.damageVisual>0?.14f:.47f;
 o.rect(297,315,44,31,rr,gg,.12f);
 o.tri(296,317,295,306,311,315,rr,gg,.12f);
 o.tri(326,315,342,306,342,317,rr,gg,.12f);
 if(atkMode){
   // Olhos ferozes + sobrancelhas cerradas no modo de ataque (unhas expostas).
   o.rect(305,328,6,5,.35f,.98f,.25f);o.rect(327,328,6,5,.35f,.98f,.25f);
   o.rect(307,329,2,3,.05f,.08f,.05f);o.rect(329,329,2,3,.05f,.08f,.05f);
   o.tri(303,324,313,327,313,329,.22f,.08f,.05f);
   o.tri(335,324,325,327,325,329,.22f,.08f,.05f);
   o.text(324,348,"GARRAS",1,.45f,1.f,.42f);
 }else{
   o.rect(305,328,6,5,.09f,.12f,.13f);o.rect(327,328,6,5,.09f,.12f,.13f);
 }
 o.rect(319,335,5,4,.95f,.66f,.72f);
 o.text(277,348,"TEO",1,.93f,.80f,.65f);
 o.text(395,306,"CHADS",2,.74f,.71f,.65f);
 o.text(417,325,std::to_string(g.remainingChads()),3,1.f,.35f,.28f);
 if(g.anyDroneSpotting()&&!g.ended()){
   o.rect(192,68,256,22,.48f,.06f,.06f,.90f);
   o.text(204,73,"DRONE AVISTOU VOCE!",2,1.f,.85f,.32f);
 }
 if(g.hydration<=0.f&&!g.ended()){
   o.rect(164,148,312,22,.42f,.08f,.06f,.90f);
   o.text(176,153,"DESIDRATADA! BEBA AGUA!",2,1.f,.78f,.35f);
 }else if(g.drinkingWater&&g.hydration<Game::MAX_HYDRATION&&!g.ended()){
   o.rect(206,148,228,22,.06f,.22f,.36f,.88f);
   o.text(220,153,"BEBENDO AGUA...",2,.55f,.92f,1.f);
 }
 if(g.churuVisual>0&&!g.ended()){
   o.rect(206,122,228,22,.16f,.22f,.06f,.88f);
   o.text(220,127,"CHURU! +1 VIDA",2,1.f,.90f,.32f);
 }
 if(g.fedorDetectado&&!g.ended()){
   o.rect(182,94,276,22,.07f,.24f,.09f,.88f);
   o.text(192,99,"FEDOR CHAD DETECTADO",2,.45f,1.f,.42f);
   o.rect(200,118,240,16,.14f,.18f,.07f,.84f);
   o.text(218,122,"MODO ATAQUE: GARRAS EXPOSTAS",1,1.f,.92f,.42f);
 }
 o.text(533,306,"MIAU",2,.75f,.72f,.63f);
 if(!g.fedorDetectado)o.text(529,325,"BLOQ",3,.45f,.45f,.48f);
 else if(g.sonicCooldown>0)o.text(542,325,"...",3,.95f,.82f,.32f);
 else o.text(542,325,"OK",3,.39f,.83f,.95f);
 if(g.nearRescue()&&!g.ended()){
   o.rect(192,240,256,25,.12f,.15f,.13f,.88f);
   o.text(204,246,"E / ENCOSTE  RESGATAR",2,.64f,1.f,.63f);
 }
 for(auto& b:g.betas)if(b.alive()&&b.alert>0){
   o.rect(194,42,252,24,.39f,.06f,.06f,.88f);
   o.text(203,48,"BETINHA SOB ATAQUE!",2,1.f,.74f,.62f);break;
 }
 if(g.damageVisual>0){
   float a=clamp(g.damageVisual*.50f,0,.23f);
   o.rect(0,0,640,284,.72f,.07f,.05f,a);
 }
 if(g.ended()){
   o.rect(72,87,496,103,.05f,.06f,.08f,.93f);
   o.rect(72,87,496,5,g.won?.18f:.75f,g.won?.65f:.12f,.14f);
   o.text(g.won?202:212,107,g.won?"VITORIA!":"DERROTA!",4,g.won?.40f:1.f,g.won?1.f:.32f,.20f);
   o.text(g.won?184:168,159,g.won?"R  PROXIMA  /  Q  SAIR":"R  REINICIAR  /  Q  SAIR",2,.88f,.85f,.71f);
 }
 if(g.time<7.f&&!g.ended()){
   o.rect(112,64,416,27,.10f,.12f,.15f,.78f);
   o.text(124,72,"FASE "+std::to_string(g.round)+": SALVE "+std::to_string(g.rescueGoal)+" BETINHAS!",2,1.f,.79f,.32f);
 }
 o.flush();
}

void capturePPM(const std::string& filename){
 std::vector<unsigned char> img(Overlay::W*Overlay::H*3);
 glReadPixels(0,0,Overlay::W,Overlay::H,GL_RGB,GL_UNSIGNED_BYTE,img.data());
 std::ofstream f(filename,std::ios::binary);
 if(!f)return;
 f<<"P6\n"<<Overlay::W<<" "<<Overlay::H<<"\n255\n";
 for(int y=Overlay::H-1;y>=0;y--)f.write(reinterpret_cast<char*>(img.data()+y*Overlay::W*3),Overlay::W*3);
}
// Computes the FPS camera eye inside Teodora's collision radius (0.35 m) and clamped away
// from walls beyond the perspective near-plane corner radius (~0.134 m), preventing X-ray wall clipping.
glm::vec3 computeFpsCamera(glm::vec3 catPos,float yaw,const std::vector<WallAABB>& walls){
  glm::vec3 head=catPos+glm::vec3(0,.73f,0);
  glm::vec3 desiredCam=head+cg::forward(yaw)*.12f;
  return clampCameraToWalls(head,desiredCam,.22f,walls);
}
} // namespace

int main(int argc,char**argv){
 int maxFrames=0;std::string capture;bool demo=false,thirdPerson=false,selfTest=false,hasSeed=false,hasOrbit=false;
 float orbitArgs[3]={0,.17f,3.7f};int perto=-1,startPhase=1,pose=0;
 bool hasLook=false;float lookArgs[6]={0,0,0,0,0,0};
 unsigned int seed=std::random_device{}();
 for(int i=1;i<argc;i++){
    std::string a=argv[i];
    if(a=="--frames"&&i+1<argc)maxFrames=std::max(1,std::atoi(argv[++i]));
    if(a=="--capture"&&i+1<argc)capture=argv[++i];
    if(a=="--demo")demo=true;
    if(a=="--third-person")thirdPerson=true;
    if(a=="--self-test")selfTest=true;
    if(a=="--seed"&&i+1<argc){seed=static_cast<unsigned int>(std::strtoul(argv[++i],nullptr,10));hasSeed=true;}
    if(a=="--phase"&&i+1<argc)startPhase=std::max(1,std::atoi(argv[++i]));
    // Capture helpers (screenshots for the report/video): fixed orbital camera, and
    // --perto N keeps the cat next to Betinha N (0-2), under the drone (3) or facing a Chad (4).
    if(a=="--orbit"&&i+3<argc){hasOrbit=true;for(float& v:orbitArgs)v=std::strtof(argv[++i],nullptr);}
    if(a=="--perto"&&i+1<argc)perto=std::atoi(argv[++i]);
    // --pose N (capturas da Teodora): 1 andando no passo maximo, 2 modo ataque, 3 patada.
    if(a=="--pose"&&i+1<argc)pose=std::atoi(argv[++i]);
    // --olhar ex ey ez fx fy fz (capturas do cenario): camera livre em (e) olhando para (f).
    if(a=="--olhar"&&i+6<argc){hasLook=true;for(float& v:lookArgs)v=std::strtof(argv[++i],nullptr);}
 }
 // A captura continua relativa ao diretorio de onde o jogo foi chamado.
 if(!capture.empty()){std::error_code ec;auto abs=std::filesystem::absolute(capture,ec);if(!ec)capture=abs.string();}
 if(!entrarNaRaizDoJogo(argc>0?argv[0]:nullptr)){
   std::cerr<<"Assets nao encontrados: o jogo precisa das pastas data/ e src/ (shaders preview_*.glsl)\n"
              "ao lado do executavel ou dois niveis acima dele (bin/Debug no repositorio).\n";
   return 2;
 }
 if(!selfTest)std::cout<<"Semente: "<<seed<<(hasSeed?" (fixa)":"")<<"  (use --seed "<<seed<<" para repetir)\n";
 if(selfTest){
   Game test(1234);
   if(!circleIntersectsWall({22.2f,0,0},.4f,test.walls[1]))return 41;
   auto slide=slideAgainstWalls({21.4f,0,0},{4.f,0,0},.35f,test.walls);
   if(slide.x>21.70f)return 42;
   test.cat.pos=test.betas[0].pos;test.rescue();
   test.cat.pos=test.betas[1].pos;test.rescue();
   if(test.saved!=2||!test.won)return 43;
   Drone d;d.update(.01f);if(d.pos.y<3.f||d.pos.y>7.f)return 44;
   Game smellTest(1234);
   smellTest.cat.pos={0,0,8}; smellTest.chads[0].pos={0,0,-5};
   smellTest.update(0.016f,{0,0,0},false,0);
   if(smellTest.fedorDetectado)return 45;
   smellTest.cat.pos={0,0,-1};
   smellTest.update(0.016f,{0,0,0},false,0);
   if(!smellTest.fedorDetectado)return 46;
   smellTest.fedorDetectado=false;
   smellTest.pawAttack(0);
   if(smellTest.attackVisual<=0.f)return 47; // patada e sempre clicavel, mesmo fora da aura
   smellTest.miau(0,0);
   if(!smellTest.shots.empty())return 47;
   smellTest.fedorDetectado=true;
   smellTest.miau(0,0);
   if(smellTest.shots.empty())return 48;
   // Random spawns: valid, reproducible with the same seed, different between seeds.
   for(unsigned int s=1;s<=200;s++){
     Game g(s);
     for(auto& b:g.betas)if(collidesWithMap(b.pos,.5f,g.walls)||glm::distance(b.pos,g.cat.pos)<7.f)return 49;
     for(auto& c:g.chads){
       if(collidesWithMap(c.pos,.45f,g.walls)||glm::distance(c.pos,g.cat.pos)<9.f)return 50;
       for(auto& b:g.betas)if(glm::distance(c.pos,b.pos)<3.f)return 50;
     }
   }
   if(Game(7).betas[0].pos!=Game(7).betas[0].pos)return 51;
   if(Game(7).betas[0].pos==Game(8).betas[0].pos)return 52;
   // Victory carries lives into the next round; defeat/manual restart resets them.
   Game c(99);c.life=5;c.won=true;c.reset(true);if(c.life!=5||c.round!=2)return 53;
   c.reset(false);if(c.life!=9||c.round!=1)return 54;
   // Every reset (victory, defeat, manual R) moves every Betinha, Chad and the drone.
   for(int r=0;r<300;r++){
     auto pb=c.betas;auto pc=c.chads;float pd=std::fmod(c.drones[0].clock,1.f);
     c.reset(r%2==0);
     size_t nb=std::min(pb.size(),c.betas.size()), nc=std::min(pc.size(),c.chads.size());
     for(size_t k=0;k<nb;k++)if(glm::distance(pb[k].pos,c.betas[k].pos)<2.5f)return 55;
     for(size_t k=0;k<nc;k++)if(glm::distance(pc[k].pos,c.chads[k].pos)<3.f)return 56;
     if(std::abs(pd-c.drones[0].clock)<.15f)return 57;
   }
   // Solid Teodora x Chad collision + contact damage + scale animation.
   Game colTest(3);
   colTest.puddles.clear();
   colTest.cat.pos={0,0,0}; colTest.chads[0].pos={0,0,.3f};
   int beforeLife=colTest.life;
   colTest.update(0.016f,{0,0,0},false,0);
   if(colTest.life!=beforeLife-1)return 58;
   if(circlesIntersectXZ(colTest.cat.pos,.34f,colTest.chads[0].pos,.47f))return 59;
   if(colTest.cat.scaleTimer<=0.f)return 60;
   // Drone vision detection (clear LOS vs blocked by wall) and Bezier tangent orientation.
   Drone dr; dr.update(.05f);
   if(!droneSeesTarget(dr.pos,{dr.pos.x,0,dr.pos.z},2.55f,colTest.walls))return 61;
   if(droneSeesTarget({-10.5f,6.2f,17.5f},{-10.5f,0,13.0f},10.f,colTest.walls))return 62;
   // Orbital camera clamped inside walls.
   glm::vec3 camClamped=clampCameraToWalls({21.0f,.7f,0},{25.0f,1.2f,0},.35f,colTest.walls);
   if(camClamped.x>=22.0f)return 63;
   // Hydration drains over time.
   if(colTest.hydration>=100.f)return 64;
   // Hydration is carried into the next round on victory and refilled on a full restart.
   Game hy(5);hy.hydration=40.f;hy.reset(true);if(hy.hydration!=40.f)return 65;
   hy.reset(false);if(hy.hydration!=100.f)return 66;
   // OBJ loader: authored vn/vt are used when present; flat normals only as a fallback.
   {
     std::vector<Vertex> vs;ObjStats os;
     if(!loadObjVertices("data/sphere.obj",vs,&os))return 67;
     if(os.authoredNormals!=vs.size())return 68;
     for(const auto& v:vs)if(glm::dot(v.n,glm::normalize(v.p))<.95f)return 69; // smooth: n follows the surface
     if(!loadObjVertices("data/cube.obj",vs,&os))return 70;
     if(os.authoredNormals!=0)return 71;
     for(const auto& v:vs){glm::vec3 a=glm::abs(v.n);if(std::max(a.x,std::max(a.y,a.z))<.999f)return 72;} // flat fallback
     if(!loadObjVertices("data/chad_skin.obj",vs,&os))return 73;
     if(os.authoredUVs!=vs.size()||os.authoredNormals!=vs.size())return 74;
     // Converted CC0 models: every corner has its own normal and atlas UV, feet at y=0.
     float teodoraMinY=1e9f;
     for(const char* f:{"teodora_corpo","teodora_cabeca","teodora_cauda","teodora_pata_de","teodora_pata_dd",
                        "teodora_pata_te","teodora_pata_td","betinha_casual","betinha_vestido","betinha_loira","drone","churu"}){
       if(!loadObjVertices(std::string("data/")+f+".obj",vs,&os))return 75;
       if(os.authoredUVs!=vs.size()||os.authoredNormals!=vs.size())return 76;
       float minY=1e9f;for(const auto& v:vs){minY=std::min(minY,v.p.y);if(v.uv.x<0||v.uv.x>1||v.uv.y<0||v.uv.y>1)return 77;}
       // Teodora: so a uniao das partes (as patas) toca o chao.
       bool part=std::string(f).rfind("teodora_",0)==0;
       if(part)teodoraMinY=std::min(teodoraMinY,minY);
       else if(std::abs(minY)>.01f)return 78;
     }
     if(std::abs(teodoraMinY)>.01f)return 78;
   }
   // Teodora em partes: pivos lidos, patas simetricas, pose neutra = malha inteira, trote em pares diagonais.
   {
     Render rr;
     if(!loadPivots("data/teodora_partes.txt",rr.teodoraPivo))return 127;
     const glm::vec3* pv=rr.teodoraPivo;
     if(std::abs(pv[T_PATA_DE].x+pv[T_PATA_DD].x)>1e-3f||std::abs(pv[T_PATA_TE].x+pv[T_PATA_TD].x)>1e-3f)return 127;
     if(pv[T_CABECA].z>=pv[T_CORPO].z||pv[T_CAUDA].z<=pv[T_CORPO].z)return 127; // cabeca na frente (-Z), cauda atras
     Cat c;c.pos={1,0,2};c.yaw=.7f;
     glm::mat4 m[TEODORA_PARTES];
     c.partMatrices(rr,0.f,m); // parada, t=0: nenhuma rotacao local
     glm::mat4 root=cg::translate(c.pos)*cg::rotate_y(c.yaw);
     for(int i=0;i<TEODORA_PARTES;i++)for(int k=0;k<4;k++)if(glm::length(m[i][k]-root[k])>1e-4f)return 128;
     c.motion=1.f;c.walkPhase=PI/2; // andando: passo maximo
     c.partMatrices(rr,0.f,m);
     auto foot=[&](int part){return glm::vec3(m[part]*glm::vec4(pv[part]-glm::vec3(0,.25f,0),1.f));};
     glm::vec3 fwd=cg::forward(c.yaw,0.f);
     float de=glm::dot(foot(T_PATA_DE),fwd),dd=glm::dot(foot(T_PATA_DD),fwd),te=glm::dot(foot(T_PATA_TE),fwd),td=glm::dot(foot(T_PATA_TD),fwd);
     float base=glm::dot(glm::vec3(m[T_CORPO]*glm::vec4(pv[T_PATA_DE]-glm::vec3(0,.25f,0),1.f)),fwd);
     if((de-base)*(dd-base)>=0.f)return 129;           // patas dianteiras em fases opostas
     if(std::abs((de-base)-(td-glm::dot(glm::vec3(m[T_CORPO]*glm::vec4(pv[T_PATA_TD]-glm::vec3(0,.25f,0),1.f)),fwd)))>1e-3f)return 129; // par diagonal junto
     (void)te;
     c.alert=true;c.partMatrices(rr,0.f,m);
     glm::vec3 tailTip=glm::vec3(m[T_CAUDA]*glm::vec4(pv[T_CAUDA]+glm::vec3(.05f,0,0),1.f))-glm::vec3(m[T_CAUDA]*glm::vec4(pv[T_CAUDA],1.f));
     if(glm::length(tailTip)<.05f*1.2f)return 130;    // cauda eriçada (mais grossa) no modo ataque
   }
   // Mapas alternados: fases impares no campus, pares no corredor; cada fase usa as paredes, o ponto
   // de partida, as curvas dos drones e a regiao de sorteio do seu mapa, e a vitoria troca de mapa.
   {
     for(int F=1;F<=8;F++)if(mapaDaFase(F)!=(F%2==0?Mapa::CORREDOR:Mapa::CAMPUS))return 131;
     for(Mapa m:{Mapa::CAMPUS,Mapa::CORREDOR}){
       const MapaInfo& mi=mapaInfo(m);
       auto w=makeWalls(m);
       if(w.size()<4||w[0].maxX!=mi.minX||w[1].minX!=mi.maxX||w[2].maxZ!=mi.minZ||w[3].minZ!=mi.maxZ)return 132;
       if(collidesWithMap(mi.catSpawn,.35f,w))return 133;
       for(const auto& curva:mi.drone)for(int k=0;k<4;k++)
         if(curva[k].x<mi.minX||curva[k].x>mi.maxX||curva[k].z<mi.minZ||curva[k].z>mi.maxZ)return 134;
     }
     for(unsigned int s=1;s<=60;s++)for(int F:{1,2,3,4}){
       Game g(s,F);
       const MapaInfo& mi=g.info();
       if(g.mapa!=mapaDaFase(F)||g.cat.pos!=mi.catSpawn)return 135;
       auto inside=[&](glm::vec3 p,float r){return p.x-r>=mi.minX&&p.x+r<=mi.maxX&&p.z-r>=mi.minZ&&p.z+r<=mi.maxZ&&!collidesWithMap(p,r,g.walls);};
       for(auto& b:g.betas)if(!inside(b.pos,.45f))return 136;
       for(auto& c:g.chads)if(!inside(c.pos,.4f))return 136;
       for(auto& cu:g.churus)if(!inside(cu.pos,.4f))return 136;
       for(auto& pu:g.puddles)if(pu.pos.x<mi.minX||pu.pos.x>mi.maxX||pu.pos.z<mi.minZ||pu.pos.z>mi.maxZ)return 136;
       for(auto& d:g.drones)if(d.p0!=mi.drone[&d-&g.drones[0]][0])return 137;
       MinimapView mv=makeMinimapView(g,false);float px,py;
       if(!mv.project(g.cat.pos,px,py))return 138;
     }
     Game v(7,1);
     v.reset(true);
     if(v.round!=2||v.mapa!=Mapa::CORREDOR||v.cat.pos!=mapaInfo(Mapa::CORREDOR).catSpawn)return 139;
     v.reset(true);
     if(v.round!=3||v.mapa!=Mapa::CAMPUS)return 139;
   }
   // Life cap (max 9) and Churus: spawns outside walls, continuous spin, +1 life capped at 9, count <= active Betinhas.
   {
     for(unsigned int s=1;s<=200;s++){
       Game g(s);
       if(g.life!=Game::MAX_LIFE)return 79;
       if(g.activeChurus()!=g.activeBetas())return 80;
       for(auto& cu:g.churus)if(collidesWithMap(cu.pos,.45f,g.walls))return 81;
     }
     Game ct(11);
     float spin0=ct.churus[0].spin;
     ct.update(0.1f,{0,0,0},false,0);
     if(ct.churus[0].spin<=spin0)return 82;
     // Collecting Churu at 9 lives stays capped at 9.
     ct.cat.pos=ct.churus[0].pos;
     ct.update(0.016f,{0,0,0},false,0);
     if(ct.life!=9||ct.churus[0].active())return 83;
     // Life > 9: damage is computed from 9 (-> 8), and healing caps at 9.
     ct.life=14;ct.contactInvuln=0.f;ct.damageCat();
     if(ct.life!=8)return 84;
     // Collecting Churu at 8 lives restores to 9.
     ct.cat.pos=ct.churus[1].pos;
     ct.update(0.016f,{0,0,0},false,0);
     if(ct.life!=9||ct.churus[1].active())return 85;
     // Active Churus on map never exceed active Betinhas (after rescue or death).
     Game lim(22);
     lim.cat.pos=lim.betas[0].pos;lim.rescue();
     if(lim.activeChurus()>lim.activeBetas())return 86;
     lim.betas[1].hp=0;lim.enforceChuruLimit();
     if(lim.activeChurus()>lim.activeBetas())return 87;
   }
   // Hydration & water puddles: drain rates (0.5/1.5/3.0 %/s), puddle refill (+20%/s capped at 100%),
   // dehydration sprint lock and -1 life every 8s until drinking.
   {
     float minRad=1e9f,maxRad=0.f;
     for(unsigned int s=1;s<=200;s++){
       Game g(s);
       float maxArea=Game::MAX_PUDDLE_AREA_FRAC*walkableMapArea(g.walls);
       if(g.puddles.empty()||g.puddles.size()>5)return 88;
       float totalArea=0.f;
       for(auto& pu:g.puddles){
         if(pu.radius<0.74f||pu.radius>1.76f)return 88;
         if(collidesWithMap(pu.pos,pu.radius,g.walls))return 89;
         totalArea+=PI*pu.radius*pu.radius;
         minRad=std::min(minRad,pu.radius);maxRad=std::max(maxRad,pu.radius);
       }
       if(totalArea>maxArea+1e-3f)return 89;
     }
     if(maxRad-minRad<0.4f)return 89;
     Game h(33);h.puddles.clear();h.chads.clear();h.churus.clear();for(auto& d:h.drones)d.pos={0,6.5f,-24};
     h.cat.pos={0,0,18.5f};
     // Walk drains 1.5%/s; sprint drains 3.0%/s.
     h.update(1.0f,{0,0,-1},false,0);
     if(std::abs(h.hydration-98.5f)>.02f)return 90;
     h.update(1.0f,{0,0,-1},true,0);
     if(std::abs(h.hydration-95.5f)>.02f)return 91;
     // Puddle refills +20%/s capped at 100%.
     h.hydration=70.f;
     h.puddles.push_back({h.cat.pos,1.15f,0.f});
     h.update(1.0f,{0,0,0},false,0);
     if(std::abs(h.hydration-90.f)>.02f||!h.drinkingWater)return 92;
     h.update(1.0f,{0,0,0},false,0);
     if(std::abs(h.hydration-100.f)>.02f)return 93;
     // At 0% hydration: sprint is locked (speed stays 3.75 instead of 6.2) and -1 life every 8s.
     h.puddles.clear();h.cat.pos={0,0,18.5f};h.hydration=0.f;h.life=9;h.dehydrationTimer=0.f;
     glm::vec3 p0=h.cat.pos;
     h.update(0.1f,{0,0,-1},true,0);
     float moved=glm::distance(p0,h.cat.pos);
     if(moved>0.42f)return 94; // 0.375m expected; sprint would be 0.62m
     for(int i=0;i<78;i++)h.update(0.1f,{0,0,0},false,0); // 7.9s total: not yet
     if(h.life!=9)return 95;
     h.update(0.15f,{0,0,0},false,0); // crosses 8.0s -> -1 life
     if(h.life!=8)return 95;
     // Drinking water resets dehydration timer and restores sprint ability.
     h.puddles.push_back({h.cat.pos,1.15f,0.f});
     h.update(0.5f,{0,0,0},false,0);
     if(h.hydration<=0.f||h.dehydrationTimer!=0.f)return 96;
     h.puddles.clear();p0=h.cat.pos;
     h.update(0.1f,{0,0,-1},true,0);
     if(glm::distance(p0,h.cat.pos)<0.55f)return 97; // sprint restored (0.62m)
   }
   // P2 #19: Progressive phases formulas R(F), B(F), C(F), Cmax(F), 1->2 drones and reinforcement spawning.
   {
     const int expR[7]={2,3,3,4,4,5,5};
     const int expB[7]={3,4,4,5,5,6,6};
     const int expC[7]={3,5,7,9,11,13,15};
     const int expCmax[7]={2,2,3,3,4,4,5};
     const int expDrones[7]={1,1,1,2,2,2,2};
     for(int F=1;F<=7;F++){
       if(phaseRescueGoal(F)!=expR[F-1]||phaseTotalBetas(F)!=expB[F-1])return 98;
       if(phaseTotalChads(F)!=expC[F-1]||phaseMaxActiveChads(F)!=expCmax[F-1])return 99;
       if(phaseDroneCount(F)!=expDrones[F-1])return 100;
       Game pf(100+F,F);
       if(pf.rescueGoal!=expR[F-1]||(int)pf.betas.size()!=expB[F-1])return 101;
       if(pf.chadsTotal!=expC[F-1]||pf.chadsMaxActive!=expCmax[F-1])return 102;
       if((int)pf.drones.size()!=expDrones[F-1]||pf.aliveChads()!=expCmax[F-1])return 103;
     }
     // Advancing through victories carries lives into phase 4 with 2 drones.
     Game prog(77);
     for(int step=1;step<4;step++){prog.won=true;prog.reset(true);}
     if(prog.round!=4||prog.drones.size()!=2||prog.rescueGoal!=4||prog.betas.size()!=5)return 104;
     // Controlled reinforcement spawn: Phase 1 has C=3, Cmax=2 -> killing 1 Chad spawns the 3rd after interval.
     Game wave(88);
     wave.chads[0].hp=0;
     for(int i=0;i<40;i++)wave.update(0.1f,{0,0,0},false,0);
     if(wave.chadsSpawned!=3||wave.aliveChads()>wave.chadsMaxActive)return 105;
   }
   // P2 #18: Teodora x Betinha physical contact rescue, Chad Redpill launch, Redpill passes through walls & damages Teodora.
   {
     Game cr(41);cr.chads.clear();
     cr.cat.pos=cr.betas[0].pos+glm::vec3(.3f,0,0);
     cr.update(0.016f,{0,0,0},false,0);
     if(!cr.betas[0].saved||cr.saved!=1||cr.activeChurus()>cr.activeBetas())return 106;
     // Chad launches Redpill toward Teodora when within range.
     Game rp(42);rp.betas.clear();rp.cat.pos={0,0,0};rp.chads[0].pos={0,0,-4.5f};rp.chads[0].redpillCooldown=0.f;
     rp.update(0.016f,{0,0,0},false,0);
     if(rp.redpills.empty())return 107;
     // Redpill never collides with walls (passes straight through INF south brick wall at z=15.2).
     rp.redpills.clear();rp.chads.clear();rp.cat.pos={0,0,19.f};
     rp.redpills.push_back({{-10.5f,1.0f,17.0f},{0,0,-10.f},2.f,0.f});
     for(int i=0;i<5;i++)rp.update(0.06f,{0,0,0},false,0);
     if(rp.redpills.empty()||rp.redpills[0].pos.z>14.5f)return 108;
     // Redpill hitting Teodora deals 1 life of damage and disappears.
     rp.redpills.clear();rp.cat.pos={0,0,0};rp.life=9;rp.contactInvuln=0.f;
     rp.redpills.push_back({{0,.45f,-.3f},{0,0,5.f},2.f,0.f});
     rp.update(0.05f,{0,0,0},false,0);
     if(rp.life!=8||!rp.redpills.empty()||rp.damageVisual<=0.f)return 109;
   }
   // P2 #20: Explicit Chad FSM (PATRULHA -> PERSEGUICAO -> ATAQUE), multi-waypoint patrol and obstacle avoidance.
   {
     Game fsm(55);
     // Every spawned Chad starts in PATRULHA with >= 3 valid walkable waypoints.
     for(const auto& ch:fsm.chads){
       if(ch.state!=ChadState::PATRULHA||ch.waypoints.size()<3)return 110;
       for(const auto& wp:ch.waypoints)if(collidesWithMap(wp,.45f,fsm.walls))return 110;
     }
     // Multi-waypoint patrol cycles through 3 distinct waypoints without targets nearby.
     fsm.betas.clear();fsm.drones.clear();fsm.cat.pos={0,0,19.5f};
     fsm.chads.resize(1);
     auto& ch=fsm.chads[0];
     ch.pos={0,0,-5.f};ch.waypoints={{0,0,-5.f},{3.f,0,-5.f},{3.f,0,-8.f}};
     ch.waypointIdx=1;ch.state=ChadState::PATRULHA;ch.speed=2.5f;
     bool visitedWp2=false,wrappedToWp0=false;
     for(int i=0;i<120;i++){
       fsm.update(0.05f,{0,0,0},false,0);
       if(ch.state!=ChadState::PATRULHA)return 111;
       if(ch.waypointIdx==2)visitedWp2=true;
       if(visitedWp2&&ch.waypointIdx==0){wrappedToWp0=true;break;}
     }
     if(!visitedWp2||!wrappedToWp0)return 111;
     // Detecting Teodora transitions PATRULHA -> PERSEGUICAO (while Redpill is on cooldown).
     ch.pos={0,0,-10.f};ch.redpillCooldown=5.f;ch.cooldown=5.f;
     fsm.cat.pos={0,0,-5.5f};
     fsm.update(0.05f,{0,0,0},false,0);
     if(ch.state!=ChadState::PERSEGUICAO||!ch.targetingCat)return 112;
     // Reaching melee range of a Betinha transitions PERSEGUICAO -> ATAQUE and deals damage.
     fsm.cat.pos={0,0,19.5f};
     fsm.betas.push_back({{0,0,-9.2f},3,false,0});
     ch.pos={0,0,-10.f};ch.cooldown=0.f;ch.targetingCat=false;ch.targetBeta=-1;
     fsm.update(0.05f,{0,0,0},false,0);
     if(ch.state!=ChadState::ATAQUE||fsm.betas[0].hp!=2)return 113;
     // Losing target transitions ATAQUE -> PATRULHA cleanly.
     fsm.betas[0].saved=true;
     fsm.update(0.05f,{0,0,0},false,0);
     if(ch.state!=ChadState::PATRULHA)return 114;
     // Obstacle avoidance: chasing past the INF SW south brick wall (z=14.95..15.5) steers around instead of getting stuck.
     fsm.betas.clear();
     ch.pos={-10.5f,0,17.0f};ch.redpillCooldown=99.f;ch.cooldown=99.f;ch.avoidTimer=0.f;ch.stuckTimer=0.f;
     fsm.cat.pos={-10.5f,0,13.0f};
     float startX=ch.pos.x;
     for(int i=0;i<60;i++)fsm.update(0.05f,{0,0,0},false,0);
     if(std::abs(ch.pos.x-startX)<1.5f)return 115; // steered around toward doorway/courtyard
   }
   // P2 #31 & #33: Solid bench/car/rubble collisions and fairer Chad vs Betinha balance (spacing, LOS, cadence).
   {
     auto w=makeWalls();
     // Benches in pilotis, wrecked cars and rubble crates are solid.
     if(!collidesWithMap({-6.7f,0,6.2f},.35f,w)||!collidesWithMap({6.7f,0,-11.0f},.35f,w))return 116;
     if(!collidesWithMap({-2.8f,0,9.5f},.35f,w)||!collidesWithMap({-19.8f,0,8.5f},.35f,w))return 116;
     glm::vec3 crossBench=slideAgainstWalls({-7.6f,0,6.2f},{2.0f,0,0},.35f,w);
     if(crossBench.x>-7.35f)return 116;
     // Spawn spacing: Phase 1 Chads spawn >= 5.0 m from every Betinha across 100 seeds.
     for(unsigned int s=1;s<=100;s++){
       Game sp(s);
       for(const auto& c:sp.chads)for(const auto& b:sp.betas)
         if(glm::distance(c.pos,b.pos)<5.0f)return 117;
     }
     // Line of sight: a Chad on the opposite side of the INF SW brick wall does NOT aggro a hidden Betinha.
     Game los(61);los.betas.clear();los.drones.clear();los.cat.pos={0,0,19.5f};
     los.betas.push_back({{-10.5f,0,13.0f},3,false,0});
     los.chads.resize(1);
     los.chads[0].pos={-10.5f,0,17.0f};los.chads[0].state=ChadState::PATRULHA;los.chads[0].targetBeta=-1;
     los.update(0.05f,{0,0,0},false,0);
     if(los.chads[0].state!=ChadState::PATRULHA||los.chads[0].targetBeta>=0)return 118;
     // Attack cadence on Betinha is >= 3.0s between hits (fair rescue window).
     los.betas[0].pos={0,0,-9.2f};los.chads[0].pos={0,0,-10.f};los.chads[0].cooldown=0.f;
     los.update(0.05f,{0,0,0},false,0);
     if(los.betas[0].hp!=2||los.chads[0].cooldown<3.0f)return 119;
   }
   // FPS camera near-plane protection: pushing against outer wall, INF brick wall, pillar, bench or wrecked car never clips through.
   {
     auto w=makeWalls();
     glm::vec3 pWall=slideAgainstWalls({21.0f,0,0},{3.f,0,0},.35f,w);
     glm::vec3 pInf =slideAgainstWalls({-10.5f,0,17.0f},{0,0,-3.f},.35f,w);
     glm::vec3 pPil =slideAgainstWalls({-4.5f,0,15.05f},{-3.f,0,0},.35f,w);
     glm::vec3 pBen =slideAgainstWalls({-7.6f,0,6.2f},{3.f,0,0},.35f,w);
     glm::vec3 pCar =slideAgainstWalls({-1.0f,0,9.5f},{-3.f,0,0},.35f,w);
     // Test all cardinal/diagonal yaws facing directly into each obstacle (near-plane radius ~0.134m < 0.16m).
     for(float yaw:{0.f,PI*.5f,-PI*.5f,PI,PI*.25f,-PI*.25f,PI*.75f,-PI*.75f}){
       if(collidesWithMap(computeFpsCamera(pWall,yaw,w),.16f,w))return 120;
       if(collidesWithMap(computeFpsCamera(pInf,yaw,w),.16f,w))return 120;
       if(collidesWithMap(computeFpsCamera(pPil,yaw,w),.16f,w))return 120;
       if(collidesWithMap(computeFpsCamera(pBen,yaw,w),.16f,w))return 120;
       if(collidesWithMap(computeFpsCamera(pCar,yaw,w),.16f,w))return 120;
     }
   }
   // P2 #26: INF Campus meshes load with authored vn/vt and all 4 central blocks have penetrable doorways.
   {
     std::vector<Vertex> vs;ObjStats os;
     for(const char* f:{"campus_tijolo","campus_concreto","campus_piso","campus_metal","campus_vegetacao","campus_placa_inf",
                        "campus_placas","campus_tronco","campus_copa"}){
       if(!loadObjVertices(std::string("data/")+f+".obj",vs,&os))return 121;
       if(os.authoredUVs!=vs.size()||os.authoredNormals!=vs.size())return 121;
     }
     auto w=makeWalls();
     // Penetrable interiors & doorway entries of all 4 INF blocks (SW, SE, NW, NE).
     for(glm::vec3 pt:{glm::vec3(-15.5f,0,15.2f),glm::vec3(-11.0f,0,11.0f),glm::vec3(12.8f,0,15.2f),glm::vec3(11.0f,0,11.0f),
                       glm::vec3(-12.8f,0,-4.8f),glm::vec3(-11.0f,0,-8.0f),glm::vec3(12.8f,0,-4.8f),glm::vec3(11.0f,0,-8.0f)}){
       if(collidesWithMap(pt,.35f,w))return 122;
     }
   }
   // P2 #36: 3rd camera (cg::ortho + cg::viewUp top-down orthographic minimap projection & viewport bounds).
   {
     glm::mat4 orthoM=cg::ortho(-23.5f,23.5f,-25.f,25.f,1.f,60.f);
     glm::vec4 cCenter=orthoM*glm::vec4(0.f,0.f,-30.5f,1.f);
     glm::vec4 cMin   =orthoM*glm::vec4(-23.5f,-25.f,-1.f,1.f);
     glm::vec4 cMax   =orthoM*glm::vec4(23.5f,25.f,-60.f,1.f);
     if(std::abs(cCenter.x)>1e-4f||std::abs(cCenter.y)>1e-4f||std::abs(cCenter.z)>1e-4f)return 123;
     if(std::abs(cMin.x+1.f)>1e-4f||std::abs(cMin.y+1.f)>1e-4f||std::abs(cMin.z+1.f)>1e-4f)return 123;
     if(std::abs(cMax.x-1.f)>1e-4f||std::abs(cMax.y-1.f)>1e-4f||std::abs(cMax.z-1.f)>1e-4f)return 123;
     // Top-down view matrix (up = -Z) has no singularity: North (-Z) maps to +Y, East (+X) maps to +X.
     glm::mat4 topView=cg::viewUp({0.f,34.f,-2.f},{0.f,0.f,-2.f},{0.f,0.f,-1.f});
     glm::vec4 northPt=topView*glm::vec4(0.f,0.f,-12.f,1.f);
     glm::vec4 eastPt =topView*glm::vec4(10.f,0.f,-2.f,1.f);
     if(!std::isfinite(northPt.x)||!std::isfinite(northPt.y)||northPt.y<=0.f||eastPt.x<=0.f)return 124;
     // Minimap projects Teodora strictly inside the top-left viewport in both Full and Zoomed modes.
     Game mmGame(91);
     for(bool zoomed:{false,true}){
       MinimapView mv=makeMinimapView(mmGame,zoomed);
       float px=0,py=0;
       if(!mv.project(mmGame.cat.pos,px,py))return 125;
       if(px<MinimapView::X||px>MinimapView::X+MinimapView::W||py<MinimapView::Y||py>MinimapView::Y+MinimapView::H)return 125;
     }
   }
   {
     // Materiais Blinn-Phong: superficies lisas (metal, plastico, verniz, agua) tem brilho mais
     // concentrado e intenso que as foscas (tijolo, concreto, tecido, pelo).
     for(Material liso:{mat::METAL,mat::PLASTICO,mat::VERNIZ,mat::AGUA})
       for(Material fosco:{mat::TIJOLO,mat::CONCRETO,mat::TECIDO,mat::PELO})
         if(liso.shininess<=fosco.shininess||liso.ks<=fosco.ks)return 126;
   }
   // P4 #37/#38: gotas 3D de agua e sangue (malha droplet.obj, orientacao por velocidade e tipos de particula).
   {
     std::vector<Vertex> vs;ObjStats os;
     if(!loadObjVertices("data/droplet.obj",vs,&os)||vs.empty())return 140;
     if(os.authoredUVs!=vs.size()||os.authoredNormals!=vs.size())return 140;
     for(glm::vec3 vel:{glm::vec3(1.5f,2.0f,-1.0f),glm::vec3(0.f,3.0f,0.f),glm::vec3(0.f,-4.0f,0.f),glm::vec3(-2.f,-1.5f,2.5f)}){
       glm::mat4 m=Render::dropletModelMatrix({1.f,2.f,3.f},vel,{1.f,1.f,1.f});
       glm::vec3 tipDir=glm::normalize(glm::vec3(m*glm::vec4(0.f,1.f,0.f,0.f)));
       if(glm::dot(tipDir,glm::normalize(-vel))<.999f)return 141;
     }
     // Beber agua gera gotas WATER (nunca SPARK).
     Game wGame(42);
     wGame.hydration=50.f;wGame.waterFxTimer=0.f;wGame.particles.clear();
     wGame.cat.pos=wGame.puddles[0].pos;
     wGame.update(0.05f,{0,0,0},false,0);
     if(wGame.particles.empty())return 142;
     for(const auto& p:wGame.particles)if(p.kind!=ParticleKind::WATER)return 142;
     // Dano em Teodora e Chad gera gotas BLOOD.
     Game bGame(42);
     bGame.particles.clear();
     bGame.damageCat(true);
     if(bGame.particles.empty())return 143;
     for(const auto& p:bGame.particles)if(p.kind!=ParticleKind::BLOOD)return 143;
     bGame.particles.clear();
     bGame.chads[0].pos=bGame.cat.pos+glm::vec3(0,0,-1.4f);
     bGame.attackCooldown=0.f;
     bGame.pawAttack(0.f);
     if(bGame.particles.empty())return 143;
     for(const auto& p:bGame.particles)if(p.kind!=ParticleKind::BLOOD)return 143;
   }
   std::cout<<"OK: gotas 3D de agua e sangue (droplet.obj + orientacao por velocidade), Teodora em partes com animacao hierarquica (cauda, cabeca, patas), materiais Blinn-Phong por objeto, minimapa 3D ortografico (cg::ortho + cg::viewUp + viewport), mapa INF Campus do Vale (4 blocos penetraveis + 7 entorno + ceu DOOM), colisoes (paredes/bancos/carros/entidades/drone/camera-FPS+orbital/redpill), FSM Chads (PATRULHA/PERSEGUICAO/ATAQUE + waypoints + desvio + LOS Betinha), fases progressivas (R/B/C/Cmax + 1-2 drones), resgates (contato+E), vitoria, Bezier+tangente, escala, hidratacao+pocas+desidratacao, vidas (max 9), churus, fedor (5m), miado sonico, spawns aleatorios, estado entre rodadas e leitura de OBJ (vn/vt).\n";
   return 0;
 }
 if(!glfwInit()){std::cerr<<"GLFW sem suporte a video/driver.\n";return 1;}
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 GLFWwindow* window=glfwCreateWindow(WIDTH,HEIGHT,"APOCALIPTIC KITTENS | INF DOOM PROTOTYPE",nullptr,nullptr);
 if(!window){std::cerr<<"Falha ao abrir janela OpenGL.\n";glfwTerminate();return 2;}
 glfwMakeContextCurrent(window);glfwSwapInterval(1);
 if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
   std::cerr<<"GLAD indisponivel\n";glfwDestroyWindow(window);glfwTerminate();return 3;
 }
 glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
 Input st;st.game=Game(seed,startPhase);st.fps=!thirdPerson;glfwSetWindowUserPointer(window,&st);
 if(hasOrbit){st.fps=false;st.orbitYaw=orbitArgs[0];st.orbitPitch=orbitArgs[1];st.orbitDist=orbitArgs[2];}
 glfwSetKeyCallback(window,key_cb);glfwSetCursorPosCallback(window,mouse_cb);
 glfwSetMouseButtonCallback(window,button_cb);glfwSetScrollCallback(window,scroll_cb);
 glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
 Render renderer;Overlay hud;PixelFramebuffer lowRes;
 int result=0;
 if(!renderer.init()||!hud.init()||!lowRes.init())result=4;
 else{
   double before=glfwGetTime();int frame=0;float accumulator=0;
   while(!glfwWindowShouldClose(window)){
     glfwPollEvents();
     double now=glfwGetTime();float elapsed=clamp(static_cast<float>(now-before),0,.10f);
     before=now;accumulator=std::min(accumulator+elapsed,.20f);
     if(st.attack){st.game.pawAttack(st.fps?st.yaw:st.game.cat.yaw);st.attack=false;}
     if(st.sonic){st.game.miau(st.fps?st.yaw:st.game.cat.yaw,st.fps?st.pitch:0);st.sonic=false;}
     if(st.rescue){st.game.rescue();st.rescue=false;}
     const auto key=[&](int k){return st.keys[k];};
     constexpr float fixedStep=1.f/60.f;
     for(int j=0;accumulator>=fixedStep&&j<6;j++,accumulator-=fixedStep){
       float movementYaw=st.fps?st.yaw:st.orbitYaw;
       glm::vec3 fw=cg::forward(movementYaw),right{std::cos(movementYaw),0,-std::sin(movementYaw)};
       glm::vec3 move(0);
       if(key(GLFW_KEY_W))move+=glm::vec3(fw.x,0,fw.z);
       if(key(GLFW_KEY_S))move-=glm::vec3(fw.x,0,fw.z);
       if(key(GLFW_KEY_D))move+=right;
       if(key(GLFW_KEY_A))move-=right;
       if(demo&&glm::length(move)<.01f)move=glm::vec3(0,0,-1);
       float facing=st.yaw;
       if(!st.fps&&glm::length(move)>.02f)facing=std::atan2(-move.x,-move.z);
       st.game.update(fixedStep,move,key(GLFW_KEY_LEFT_SHIFT)||key(GLFW_KEY_RIGHT_SHIFT),facing);
     }
     if(perto>=0&&perto<3&&perto<(int)st.game.betas.size()){
       // Cat 1.8 m from the Betinha, on the side facing the corridor center; camera behind the cat.
       glm::vec3 target=st.game.betas[perto].pos,toCenter=glm::vec3(0,0,-9)-target;toCenter.y=0;
       st.game.cat.pos=target+glm::normalize(toCenter)*1.8f;
       glm::vec3 d=target-st.game.cat.pos;st.orbitYaw=std::atan2(-d.x,-d.z);st.game.cat.yaw=st.orbitYaw;
     }else if(perto==4&&!st.game.chads.empty()){
       // Cat 3.2 m from the first Chad (inside the 5 m Aura), looking at him.
       glm::vec3 target=st.game.chads[0].pos,toCenter=glm::vec3(0,0,0)-target;toCenter.y=0;
       if(glm::length(toCenter)<.1f)toCenter={0,0,1};
       st.game.cat.pos=target+glm::normalize(toCenter)*3.2f;
       glm::vec3 d=target-st.game.cat.pos;st.yaw=st.orbitYaw=st.game.cat.yaw=std::atan2(-d.x,-d.z);
     }else if(perto>=0&&!st.game.drones.empty())st.game.cat.pos={st.game.drones[0].pos.x,0,st.game.drones[0].pos.z};
     if(pose==1){st.game.cat.motion=1.f;st.game.cat.walkPhase=PI/2;}
     if(pose==2)st.game.cat.alert=true;
     if(pose==3)st.game.cat.swipe=1.f;
     glm::vec3 camera,focus;
     if(st.fps){
       camera=computeFpsCamera(st.game.cat.pos,st.yaw,st.game.walls);
       focus=camera+cg::forward(st.yaw,st.pitch)*6.f;
     }else{
       focus=(perto==3&&!st.game.drones.empty())?st.game.drones[0].pos:st.game.cat.pos+glm::vec3(0,.67f,0);
       glm::vec3 direction=cg::forward(st.orbitYaw,st.orbitPitch);
       camera=focus-direction*st.orbitDist+glm::vec3(0,.18f,0);
       camera=clampCameraToWalls(focus,camera,.35f,st.game.walls);
     }
     if(hasLook){camera={lookArgs[0],lookArgs[1],lookArgs[2]};focus={lookArgs[3],lookArgs[4],lookArgs[5]};}
     glBindFramebuffer(GL_FRAMEBUFFER,lowRes.framebuffer);
     glViewport(0,0,Overlay::W,Overlay::H);
     glClearColor(.18f,.075f,.055f,1);
     glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
     renderer.begin(cg::view(camera,focus),cg::perspective(83.f*PI/180.f,(float)Overlay::W/Overlay::H),camera);
     st.game.draw(renderer);
     // FPS: a Teodora existe fisicamente no mundo, mas seu modelo completo
     // nao e desenhado. Somente as orelhas do overlay FPS aparecem no HUD.
     // Terceira pessoa: renderiza a gata integralmente.
     if(!st.fps)st.game.cat.draw(renderer,st.game.time);
     st.game.drawTranslucent(renderer);
     // 3a camera (projecao ortografica top-down) renderizada no canto superior esquerdo (P2 #36).
     MinimapView mmView=makeMinimapView(st.game,st.minimapZoom);
     drawMinimap3D(renderer,st.game,mmView);
     drawHUD(hud,st,mmView);
     if(!capture.empty()&&maxFrames>0&&frame+1==maxFrames)capturePPM(capture);
     int w=WIDTH,h=HEIGHT;glfwGetFramebufferSize(window,&w,&h);
     glBindFramebuffer(GL_READ_FRAMEBUFFER,lowRes.framebuffer);
     glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
     glBlitFramebuffer(0,0,Overlay::W,Overlay::H,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
     glBindFramebuffer(GL_FRAMEBUFFER,0);
     glfwSwapBuffers(window);
     if(maxFrames>0&&++frame>=maxFrames)break;
   }
 }
 lowRes.destroy();hud.destroy();renderer.destroy();glfwDestroyWindow(window);glfwTerminate();return result;
}
