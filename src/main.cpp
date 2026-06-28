#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <stb/stb_image.h>
#include "Shader.h"
#include "Camera.h"
#include "teapot_data.h"
#include "TextRenderer.h"

constexpr int   SCR_W    = 1280, SCR_H = 720;
constexpr float ROOM_W   = 20.f, ROOM_H = 6.f, ROOM_D = 20.f;
constexpr float P_MARGIN = 0.4f;

Camera camera(glm::vec3(4.f, 1.7f, 7.f));
float  lastX = SCR_W/2.f, lastY = SCR_H/2.f;
bool   firstMouse = true;
float  gDt = 0.f, lastFrame = 0.f;
bool   wireframe = false;
bool   flashOn   = false;

void onResize(GLFWwindow*, int w, int h) { glViewport(0,0,w,h); }
void onScroll(GLFWwindow*, double, double dy){ camera.ProcessMouseScroll((float)dy); }
void onMouse(GLFWwindow*, double xd, double yd){
    float x=(float)xd, y=(float)yd;
    if(firstMouse){lastX=x;lastY=y;firstMouse=false;}
    camera.ProcessMouseMovement(x-lastX,lastY-y);
    lastX=x; lastY=y;
}
void onKey(GLFWwindow*,int key,int,int action,int){
    if(key==GLFW_KEY_F&&action==GLFW_PRESS) flashOn=!flashOn;
    if(key==GLFW_KEY_G&&action==GLFW_PRESS){
        wireframe=!wireframe;
        glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);
    }
}
void processInput(GLFWwindow* w){
    if(glfwGetKey(w,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(w,true);
    if(glfwGetKey(w,GLFW_KEY_W)==GLFW_PRESS) camera.ProcessKeyboard(FORWARD, gDt);
    if(glfwGetKey(w,GLFW_KEY_S)==GLFW_PRESS) camera.ProcessKeyboard(BACKWARD,gDt);
    if(glfwGetKey(w,GLFW_KEY_A)==GLFW_PRESS) camera.ProcessKeyboard(LEFT,    gDt);
    if(glfwGetKey(w,GLFW_KEY_D)==GLFW_PRESS) camera.ProcessKeyboard(RIGHT,   gDt);
    camera.Position.x=std::clamp(camera.Position.x,-ROOM_W*.5f+P_MARGIN,ROOM_W*.5f-P_MARGIN);
    camera.Position.z=std::clamp(camera.Position.z,-ROOM_D*.5f+P_MARGIN,ROOM_D*.5f-P_MARGIN);
}

// ── Küp vertices (pos+normal+uv, 36 vertex) ──────────────────────────────────
static const float CUBE_V[] = {
    -0.5f,-0.5f, 0.5f, 0,0,1, 0,0,   0.5f,-0.5f, 0.5f, 0,0,1, 1,0,
     0.5f, 0.5f, 0.5f, 0,0,1, 1,1,   0.5f, 0.5f, 0.5f, 0,0,1, 1,1,
    -0.5f, 0.5f, 0.5f, 0,0,1, 0,1,  -0.5f,-0.5f, 0.5f, 0,0,1, 0,0,
    -0.5f,-0.5f,-0.5f, 0,0,-1,1,0,   0.5f,-0.5f,-0.5f, 0,0,-1,0,0,
     0.5f, 0.5f,-0.5f, 0,0,-1,0,1,   0.5f, 0.5f,-0.5f, 0,0,-1,0,1,
    -0.5f, 0.5f,-0.5f, 0,0,-1,1,1,  -0.5f,-0.5f,-0.5f, 0,0,-1,1,0,
    -0.5f, 0.5f, 0.5f,-1,0,0, 1,1,  -0.5f, 0.5f,-0.5f,-1,0,0, 0,1,
    -0.5f,-0.5f,-0.5f,-1,0,0, 0,0,  -0.5f,-0.5f,-0.5f,-1,0,0, 0,0,
    -0.5f,-0.5f, 0.5f,-1,0,0, 1,0,  -0.5f, 0.5f, 0.5f,-1,0,0, 1,1,
     0.5f, 0.5f, 0.5f, 1,0,0, 0,1,   0.5f, 0.5f,-0.5f, 1,0,0, 1,1,
     0.5f,-0.5f,-0.5f, 1,0,0, 1,0,   0.5f,-0.5f,-0.5f, 1,0,0, 1,0,
     0.5f,-0.5f, 0.5f, 1,0,0, 0,0,   0.5f, 0.5f, 0.5f, 1,0,0, 0,1,
    -0.5f,-0.5f,-0.5f, 0,-1,0,0,1,   0.5f,-0.5f,-0.5f, 0,-1,0,1,1,
     0.5f,-0.5f, 0.5f, 0,-1,0,1,0,   0.5f,-0.5f, 0.5f, 0,-1,0,1,0,
    -0.5f,-0.5f, 0.5f, 0,-1,0,0,0,  -0.5f,-0.5f,-0.5f, 0,-1,0,0,1,
    -0.5f, 0.5f,-0.5f, 0,1,0, 0,1,   0.5f, 0.5f,-0.5f, 0,1,0, 1,1,
     0.5f, 0.5f, 0.5f, 0,1,0, 1,0,   0.5f, 0.5f, 0.5f, 0,1,0, 1,0,
    -0.5f, 0.5f, 0.5f, 0,1,0, 0,0,  -0.5f, 0.5f,-0.5f, 0,1,0, 0,1,
};

// ── Piramit vertices (kare taban + 4 üçgen yüz, 18 vertex) ───────────────────
// Taban y=-0.5, tepe y=+0.5, taban köşeleri x/z=±0.5
static const float PYRA_V[] = {
    // Ön (+Z): normal=(0, 0.4472, 0.8944)
    -0.5f,-0.5f, 0.5f, 0.f,0.4472f,0.8944f, 0,0,
     0.5f,-0.5f, 0.5f, 0.f,0.4472f,0.8944f, 1,0,
     0.0f, 0.5f, 0.0f, 0.f,0.4472f,0.8944f, .5f,1,
    // Sağ (+X): normal=(0.8944, 0.4472, 0)
     0.5f,-0.5f, 0.5f, 0.8944f,0.4472f,0.f, 0,0,
     0.5f,-0.5f,-0.5f, 0.8944f,0.4472f,0.f, 1,0,
     0.0f, 0.5f, 0.0f, 0.8944f,0.4472f,0.f, .5f,1,
    // Arka (-Z): normal=(0, 0.4472, -0.8944)
     0.5f,-0.5f,-0.5f, 0.f,0.4472f,-0.8944f,0,0,
    -0.5f,-0.5f,-0.5f, 0.f,0.4472f,-0.8944f,1,0,
     0.0f, 0.5f, 0.0f, 0.f,0.4472f,-0.8944f,.5f,1,
    // Sol (-X): normal=(-0.8944, 0.4472, 0)
    -0.5f,-0.5f,-0.5f,-0.8944f,0.4472f,0.f, 0,0,
    -0.5f,-0.5f, 0.5f,-0.8944f,0.4472f,0.f, 1,0,
     0.0f, 0.5f, 0.0f,-0.8944f,0.4472f,0.f, .5f,1,
    // Taban (2 üçgen, normal=(0,-1,0))
    -0.5f,-0.5f,-0.5f, 0,-1,0, 0,1,
     0.5f,-0.5f,-0.5f, 0,-1,0, 1,1,
     0.5f,-0.5f, 0.5f, 0,-1,0, 1,0,
    -0.5f,-0.5f,-0.5f, 0,-1,0, 0,1,
     0.5f,-0.5f, 0.5f, 0,-1,0, 1,0,
    -0.5f,-0.5f, 0.5f, 0,-1,0, 0,0,
};

// Genel statik VAO oluşturucu
GLuint makeStaticVAO(const float* data, size_t bytes){
    GLuint vao,vbo;
    glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,bytes,data,GL_STATIC_DRAW);
    const int S=8*(int)sizeof(float);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,S,(void*)0);              glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,S,(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,S,(void*)(6*sizeof(float)));glEnableVertexAttribArray(2);
    return vao;
}

// UV küre (prosedürel)
GLuint buildSphereVAO(int& count){
    const int ST=18,SL=36;
    const float PI=3.14159265f;
    std::vector<float> v;
    v.reserve(ST*SL*6*8);
    auto push=[&](float phi,float theta){
        float nx=sinf(phi)*cosf(theta), ny=cosf(phi), nz=sinf(phi)*sinf(theta);
        v.push_back(nx*.5f); v.push_back(ny*.5f); v.push_back(nz*.5f);
        v.push_back(nx);     v.push_back(ny);     v.push_back(nz);
        v.push_back(theta/(2*PI)); v.push_back(phi/PI);
    };
    for(int i=0;i<ST;i++){
        float p1=PI*i/ST, p2=PI*(i+1)/ST;
        for(int j=0;j<SL;j++){
            float t1=2*PI*j/SL, t2=2*PI*(j+1)/SL;
            push(p1,t1); push(p2,t1); push(p2,t2);
            push(p1,t1); push(p2,t2); push(p1,t2);
        }
    }
    count=(int)v.size()/8;
    GLuint vao,vbo;
    glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);
    const int S=8*(int)sizeof(float);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,S,(void*)0);              glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,S,(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,S,(void*)(6*sizeof(float)));glEnableVertexAttribArray(2);
    return vao;
}

// ── Prosedürel texture ────────────────────────────────────────────────────────
using Pixels=std::vector<unsigned char>;
static unsigned char u8(float v){return(unsigned char)(std::clamp(v,0.f,1.f)*255.f+.5f);}

Pixels genChecker(int sz,int tile,float r1,float g1,float b1,float r2,float g2,float b2){
    Pixels p(sz*sz*3);
    for(int y=0;y<sz;y++) for(int x=0;x<sz;x++){
        bool e=((x/tile)^(y/tile))&1;
        int i=(y*sz+x)*3;
        p[i]=u8(e?r2:r1); p[i+1]=u8(e?g2:g1); p[i+2]=u8(e?b2:b1);
    }
    return p;
}

Pixels genBrick(int w,int h,int bW,int bH,int mort,
                float br,float bg,float bb,float mr,float mg,float mb){
    Pixels p(w*h*3);
    for(int y=0;y<h;y++){
        int row=y/bH,ly=y%bH,off=(row&1)*(bW/2);
        for(int x=0;x<w;x++){
            int lx=(x+off)%bW;
            bool m2=(ly<mort)||(lx<mort);
            float r=m2?mr:br,g=m2?mg:bg,b=m2?mb:bb;
            if(!m2){unsigned id=(unsigned)(row*997+(x+off)/bW);
                float dv=((float)((id*1664525u+1013904223u)&0xFF)/255.f-.5f)*.06f;
                r+=dv;g+=dv;b+=dv;}
            int i=(y*w+x)*3;
            p[i]=u8(r);p[i+1]=u8(g);p[i+2]=u8(b);
        }
    }
    return p;
}

Pixels genGradient(int w,int h,float tlr,float tlg,float tlb,
                   float trr,float trg,float trb,
                   float blr,float blg,float blb,
                   float brr,float brg,float brb){
    Pixels p(w*h*3);
    auto lp=[](float a,float b,float t){return a+(b-a)*t;};
    for(int y=0;y<h;y++){float tv=(float)y/(h-1);
        for(int x=0;x<w;x++){float tu=(float)x/(w-1);
            int i=(y*w+x)*3;
            p[i]  =u8(lp(lp(blr,brr,tu),lp(tlr,trr,tu),tv));
            p[i+1]=u8(lp(lp(blg,brg,tu),lp(tlg,trg,tu),tv));
            p[i+2]=u8(lp(lp(blb,brb,tu),lp(tlb,trb,tu),tv));
        }
    }
    return p;
}

GLuint makeTex(int w,int h,const Pixels& d){
    GLuint t; glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,d.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    return t;
}

// Dosyadan texture yükle (başarısız olursa 0 döner)
GLuint loadTex(const char* path){
    int w,h,ch;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* data=stbi_load(path,&w,&h,&ch,3);
    if(!data){ fprintf(stderr,"loadTex hata: %s\n",path); return 0; }
    GLuint t; glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    stbi_image_free(data);
    return t;
}

// ═════════════════════════════════════════════════════════════════════════════
int main(){
    if(!glfwInit()){std::cerr<<"GLFW hata\n";return -1;}
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES,4);

    GLFWwindow* win=glfwCreateWindow(SCR_W,SCR_H,
        "Sanal Muze | WASD:hareket  F:tel-kafes  ESC:cikis",nullptr,nullptr);
    if(!win){std::cerr<<"Pencere hatasi\n";glfwTerminate();return -1;}
    glfwMakeContextCurrent(win);
    glfwSetFramebufferSizeCallback(win,onResize);
    glfwSetCursorPosCallback(win,onMouse);
    glfwSetScrollCallback(win,onScroll);
    glfwSetKeyCallback(win,onKey);
    glfwSetInputMode(win,GLFW_CURSOR,GLFW_CURSOR_DISABLED);

    glewExperimental=GL_TRUE;
    if(glewInit()!=GLEW_OK){std::cerr<<"GLEW hata\n";return -1;}
    glEnable(GL_DEPTH_TEST); glEnable(GL_MULTISAMPLE);

    Shader shader("shaders/basic.vert","shaders/basic.frag");
    Shader lightSh("shaders/light.vert","shaders/light.frag");
    Shader textSh("shaders/text.vert","shaders/text.frag");

    // Tablo ismi HUD için yazı renderlayıcı
    TextRenderer tr;
    tr.init("C:/Windows/Fonts/arial.ttf", 46.f);  // Arial her Windows'ta mevcut

    // VAO'lar
    GLuint cubeVAO    = makeStaticVAO(CUBE_V, sizeof(CUBE_V));
    GLuint pyramidVAO = makeStaticVAO(PYRA_V, sizeof(PYRA_V));
    int    sphereN    = 0;
    GLuint sphereVAO  = buildSphereVAO(sphereN);
    int    teapotN    = 0;
    GLuint teapotVAO  = buildTeapotVAO(teapotN, 10);

    shader.use(); shader.setInt("tex",0);

    // Textureler
    GLuint texFloor=makeTex(512,512,genChecker(512,32,0.72f,0.70f,0.65f,0.86f,0.84f,0.80f));
    GLuint texWall =makeTex(512,256,genBrick(512,256,64,32,4,0.68f,0.38f,0.26f,0.62f,0.60f,0.58f));
    GLuint texCeil =makeTex(256,256,genChecker(256,128,0.94f,0.94f,0.92f,0.87f,0.87f,0.85f));

    // Tablo resimleri — paintings[] sırasıyla eşleştirilmiş
    const char* paintingFiles[8]={
        "image/Van_Gogh_-_Starry_Night_-_Google_Art_Project.jpg",                           // [0] NE kuzey: The Starry Night
        "image/Sandro_Botticelli_-_La_nascita_di_Venere_-_Google_Art_Project_-_edited.jpg", // [1] NE doğu:  The Birth of Venus
        "image/thumbs_b_c_22fd92a16dec409f7e608315dad7fd55.jpg",                            // [2] NW kuzey: Mona Lisa
        "image/meisje_met_de_parel.jpg",                                                     // [3] NW batı:  Girl with a Pearl Earring
        "image/2429.jpg",                                                                    // [4] SW güney: The Scream
        "image/Picasso_Guernica.jpg",                                                        // [5] SW batı:  Guernica
        "image/WLA_metmuseum_Water_Lilies_by_Claude_Monet.jpg",                             // [6] SE güney: Water Lilies
        "image/The-Persistence-of-Memory-canvas-collection-Salvador-1931.jpg",              // [7] SE doğu:  The Persistence of Memory
    };
    GLuint texPaint[8];
    for(int i=0;i<8;i++) texPaint[i]=loadTex(paintingFiles[i]);

    // Sahne
    // Işık pozisyonları: [0]=SW(piramit), [1]=SE(teapot), [2]=NW(küp), [3]=NE(küre)
    const glm::vec3 lightPos[]={
        {-5.f,ROOM_H-.3f,-5.f},{5.f,ROOM_H-.3f,-5.f},
        {-5.f,ROOM_H-.3f, 5.f},{5.f,ROOM_H-.3f, 5.f}};
    // Her odaya farklı renk: sarı, kırmızı, beyaz, mavi
    const glm::vec3 lightColors[]={
        {1.00f,0.82f,0.18f},  // SW: altın sarısı (piramit)
        {1.00f,0.32f,0.22f},  // SE: parlak kırmızı (teapot)
        {1.00f,0.97f,0.90f},  // NW: sıcak beyaz (küp)
        {0.42f,0.65f,1.00f},  // NE: soğuk mavi (küre)
    };

    // shape: 0=küp  1=küre  2=piramit  3=Utah Teapot
    // anim:  0=döner  1=zıplar  2=büyü-küçül  3=yavaş döner
    struct Exhibit{glm::vec3 pos,col; int anim,shape;};
    // Her oda için 1 sergi, oda merkezlerinde (±5, 0, ±5)
    const Exhibit exhibits[]={
        {{-5.f,0.f, 5.f},{0.82f,0.60f,0.18f},0,0},  // NW: küp,         döner
        {{ 5.f,0.f, 5.f},{0.25f,0.50f,0.85f},1,1},  // NE: küre,        zıplar
        {{-5.f,0.f,-5.f},{0.72f,0.22f,0.80f},2,2},  // SW: piramit,     büyü-küçül
        {{ 5.f,0.f,-5.f},{0.85f,0.55f,0.20f},3,3},  // SE: Utah Teapot, yavaş döner
    };

    struct Painting{glm::vec3 pos; float rotY;};
    // 8 tablo: 4 oda, her odada 2 tablo (dış duvarlarda, oda merkezine göre)
    const Painting paintings[]={
        // NE (x>0, z>0): küre — kuzey duvar + doğu duvar
        {{ 5.f,2.8f, (ROOM_D*.5f)-.12f},180.f},
        {{ (ROOM_W*.5f)-.12f,2.8f, 5.f}, -90.f},
        // NW (x<0, z>0): küp — kuzey duvar + batı duvar
        {{-5.f,2.8f, (ROOM_D*.5f)-.12f},180.f},
        {{-(ROOM_W*.5f)+.12f,2.8f, 5.f},  90.f},
        // SW (x<0, z<0): piramit — güney duvar + batı duvar
        {{-5.f,2.8f,-(ROOM_D*.5f)+.12f},  0.f},
        {{-(ROOM_W*.5f)+.12f,2.8f,-5.f},  90.f},
        // SE (x>0, z<0): Utah Teapot — güney duvar + doğu duvar
        {{ 5.f,2.8f,-(ROOM_D*.5f)+.12f},  0.f},
        {{ (ROOM_W*.5f)-.12f,2.8f,-5.f}, -90.f},
    };
    // 8 tablonun isimleri (paintings[] ile aynı sırada)
    const char* paintingNames[8]={
        "The Starry Night",           // NE kuzey
        "The Birth of Venus",         // NE doğu
        "Mona Lisa",                  // NW kuzey
        "Girl with a Pearl Earring",  // NW batı
        "The Scream",                 // SW güney
        "Guernica",                   // SW batı
        "Water Lilies",               // SE güney
        "The Persistence of Memory",  // SE doğu
    };
    const glm::vec3 frameCol(0.28f,0.20f,0.07f);

    // ── Tablo spotları: her tablo için 1 spotlight ────────────────────────────
    // Spotlight duvardan 0.8m içeride, tablo üstünde (y=5.5)
    // Facing = tablonun baktığı yön (rotY'dan) → odaya doğru
    struct Spotlight{ glm::vec3 pos, dir; };
    Spotlight spots[8];
    {
        constexpr float SPY=5.5f, WOFF=0.8f;
        for(int i=0;i<8;i++){
            const auto& p=paintings[i];
            float ry=glm::radians(p.rotY);
            glm::vec3 facing(sinf(ry),0.f,cosf(ry));  // tablonun baktığı yön
            glm::vec3 sp=p.pos;
            sp.y=SPY;
            sp+=facing*WOFF;  // odaya doğru kaydır
            glm::vec3 dir=glm::normalize(p.pos-sp);
            spots[i]={sp,dir};
        }
    }

    // ── Yardımcılar ──────────────────────────────────────────────────────────
    auto trs=[](glm::vec3 t,glm::vec3 s,float ry=0.f){
        glm::mat4 m(1.f);
        m=glm::translate(m,t);
        if(ry)m=glm::rotate(m,glm::radians(ry),glm::vec3(0,1,0));
        return glm::scale(m,s);
    };

    // draw: herhangi bir VAO + vertex sayısı
    auto draw=[&](GLuint dVAO,int dN,const glm::mat4& m,glm::vec3 col,
                  GLuint texID=0,float uvS=1.f){
        shader.setMat4("model",m);
        shader.setFloat("uvScale",uvS);
        if(texID){
            shader.setBool("useTexture",true);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D,texID);
        }else{
            shader.setBool("useTexture",false);
            shader.setVec3("objectColor",col);
        }
        glBindVertexArray(dVAO);
        glDrawArrays(GL_TRIANGLES,0,dN);
    };

    // Ara duvar sabitleri (collision + çizim için)
    constexpr float DOOR_W=3.f, DOOR_H=3.5f;
    constexpr float DC=5.f;             // kapı merkezi (yarı-oda ortası)
    constexpr float DS=DC-DOOR_W*.5f;  // 3.5 – kapı başlangıcı
    constexpr float DE=DC+DOOR_W*.5f;  // 6.5 – kapı sonu

    // HUD durumu
    float hudAlpha   = 0.f;
    int   hudPainting = -1;  // gösterilen tablo indeksi

    // ── Ana döngü ─────────────────────────────────────────────────────────────
    while(!glfwWindowShouldClose(win)){
        float t=(float)glfwGetTime();
        gDt=t-lastFrame; lastFrame=t;
        float prevX=camera.Position.x, prevZ=camera.Position.z;
        processInput(win);
        // Kapı bölgesi: yarı-oda merkezinde, |v| ∈ [3.5, 6.5]
        auto inDoor=[](float v){float a=fabsf(v);return a>3.5f&&a<6.5f;};
        constexpr float WF=0.30f;  // duvar yarı-kalınlığı(0.075) + near-clip(0.10) + margin
        // Z duvarı (z=0): x kapı bölgesinde değilse z geçişini durdur
        if(!inDoor(camera.Position.x)){
            if(prevZ>=0.f) camera.Position.z=std::max(camera.Position.z, WF);
            else           camera.Position.z=std::min(camera.Position.z,-WF);
        }
        // X duvarı (x=0): z kapı bölgesinde değilse x geçişini durdur
        if(!inDoor(camera.Position.z)){
            if(prevX>=0.f) camera.Position.x=std::max(camera.Position.x, WF);
            else           camera.Position.x=std::min(camera.Position.x,-WF);
        }

        // ── Tablo yakınlık tespiti (HUD) ────────────────────────────────────────
        {
            constexpr float SHOW=3.0f, FADE=5.0f;
            float bestDist=FADE+1.f; int bestIdx=-1;
            for(int i=0;i<8;i++){
                float d=glm::distance(camera.Position, paintings[i].pos);
                if(d<bestDist){bestDist=d; bestIdx=i;}
            }
            float target=0.f;
            if(bestIdx>=0){
                if(bestDist<SHOW) target=1.f;
                else if(bestDist<FADE) target=1.f-(bestDist-SHOW)/(FADE-SHOW);
                if(target>0.f) hudPainting=bestIdx;
            }
            hudAlpha+=std::min(1.f,gDt*4.f)*(target-hudAlpha);
            if(hudAlpha<0.01f){hudAlpha=0.f; hudPainting=-1;}
        }

        // Kaidelere silindir çarpışması
        for(auto& ex:exhibits){
            float dx=camera.Position.x-ex.pos.x, dz=camera.Position.z-ex.pos.z;
            float d2=dx*dx+dz*dz;
            const float minD=0.70f;
            if(d2<minD*minD&&d2>1e-4f){float d=std::sqrt(d2);
                camera.Position.x=ex.pos.x+dx/d*minD;
                camera.Position.z=ex.pos.z+dz/d*minD;}
        }

        glClearColor(0.02f,0.02f,0.02f,1.f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        glm::mat4 proj=glm::perspective(glm::radians(camera.Fov),(float)SCR_W/SCR_H,0.1f,100.f);
        glm::mat4 view=camera.GetViewMatrix();

        shader.use();
        shader.setMat4("projection",proj);
        shader.setMat4("view",view);
        shader.setVec3("viewPos",camera.Position);
        shader.setBool("flashOn",flashOn);
        shader.setVec3("flashPos",camera.Position);
        shader.setVec3("flashDir",camera.Front);
        for(int i=0;i<4;i++){
            shader.setVec3("lightPos["+std::to_string(i)+"]",lightPos[i]);
            shader.setVec3("lightColor["+std::to_string(i)+"]",lightColors[i]);
        }
        // Tablo spotları
        shader.setFloat("spotCutoff", cosf(glm::radians(18.f)));
        shader.setFloat("spotOuter",  cosf(glm::radians(26.f)));
        for(int s=0;s<8;s++){
            shader.setVec3("spotPos["+std::to_string(s)+"]",spots[s].pos);
            shader.setVec3("spotDir["+std::to_string(s)+"]",spots[s].dir);
        }

        // Müze yüzeyleri
        draw(cubeVAO,36,trs({0,-.05f,0},{ROOM_W,.1f,ROOM_D}),{},texFloor,10.f);
        draw(cubeVAO,36,trs({0,ROOM_H+.05f,0},{ROOM_W,.1f,ROOM_D}),{},texCeil,4.f);
        draw(cubeVAO,36,trs({0,ROOM_H*.5f,-(ROOM_D*.5f+.05f)},{ROOM_W,ROOM_H,.1f}),{},texWall,7.f);
        draw(cubeVAO,36,trs({0,ROOM_H*.5f,  ROOM_D*.5f+.05f}, {ROOM_W,ROOM_H,.1f}),{},texWall,7.f);
        draw(cubeVAO,36,trs({-(ROOM_W*.5f+.05f),ROOM_H*.5f,0},{.1f,ROOM_H,ROOM_D}),{},texWall,7.f);
        draw(cubeVAO,36,trs({  ROOM_W*.5f+.05f, ROOM_H*.5f,0},{.1f,ROOM_H,ROOM_D}),{},texWall,7.f);

        // ── Ara duvarlar (haç): her yarı-duvar ortasında 1 kapı (toplam 4 kapı) ───
        // Kapı merkezi: ±5  |  Kapı açıklığı: [3.5, 6.5]
        // İç parça: [0, 3.5]  dış parça: [6.5, 10]  (her biri 3.5m)
        {
        const glm::vec3 pCol(0.58f,0.52f,0.44f);
        constexpr float HH =ROOM_H*.5f;
        constexpr float LH =ROOM_H-DOOR_H;        // lento yüksekliği: 2.5
        constexpr float LY =(DOOR_H+ROOM_H)*.5f;  // lento merkezi Y: 4.75
        constexpr float DH2=DOOR_H*.5f;
        constexpr float SEG=DS;                    // parça genişliği: 3.5
        constexpr float IC =SEG*.5f;               // iç parça merkezi: 1.75
        constexpr float OC =DE+SEG*.5f;            // dış parça merkezi: 8.25

        // ── Z duvarı (z=0): sol kapı x=-5, sağ kapı x=+5 ─────────────────────
        draw(cubeVAO,36,trs({ IC,HH,0},{SEG,ROOM_H,.15f}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({-IC,HH,0},{SEG,ROOM_H,.15f}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({ OC,HH,0},{SEG,ROOM_H,.15f}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({-OC,HH,0},{SEG,ROOM_H,.15f}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({ DC,LY,0},{DOOR_W,LH,.15f}),{},texWall,1.2f);
        draw(cubeVAO,36,trs({-DC,LY,0},{DOOR_W,LH,.15f}),{},texWall,1.2f);
        draw(cubeVAO,36,trs({ DS,DH2,0},{.18f,DOOR_H,.25f}),pCol);
        draw(cubeVAO,36,trs({ DE,DH2,0},{.18f,DOOR_H,.25f}),pCol);
        draw(cubeVAO,36,trs({-DS,DH2,0},{.18f,DOOR_H,.25f}),pCol);
        draw(cubeVAO,36,trs({-DE,DH2,0},{.18f,DOOR_H,.25f}),pCol);

        // ── X duvarı (x=0): ön kapı z=+5, arka kapı z=-5 ─────────────────────
        draw(cubeVAO,36,trs({0,HH, IC},{.15f,ROOM_H,SEG}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({0,HH,-IC},{.15f,ROOM_H,SEG}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({0,HH, OC},{.15f,ROOM_H,SEG}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({0,HH,-OC},{.15f,ROOM_H,SEG}),{},texWall,1.8f);
        draw(cubeVAO,36,trs({0,LY, DC},{.15f,LH,DOOR_W}),{},texWall,1.2f);
        draw(cubeVAO,36,trs({0,LY,-DC},{.15f,LH,DOOR_W}),{},texWall,1.2f);
        draw(cubeVAO,36,trs({0,DH2, DS},{.25f,DOOR_H,.18f}),pCol);
        draw(cubeVAO,36,trs({0,DH2, DE},{.25f,DOOR_H,.18f}),pCol);
        draw(cubeVAO,36,trs({0,DH2,-DS},{.25f,DOOR_H,.18f}),pCol);
        draw(cubeVAO,36,trs({0,DH2,-DE},{.25f,DOOR_H,.18f}),pCol);

        // ── Merkez kesişim sütunu ────────────────────────────────────────────────
        draw(cubeVAO,36,trs({0,HH,0},{.28f,ROOM_H,.28f}),pCol);
        }

        // Kaideler
        for(auto& ex:exhibits)
            draw(cubeVAO,36,trs(ex.pos+glm::vec3(0,.6f,0),{0.55f,1.2f,0.55f}),
                 {0.76f,0.76f,0.74f});

        // ── Sergi nesneleri + animasyon ───────────────────────────────────────
        for(auto& ex:exhibits){
            // shape==4: Utah Teapot bottom sits at y=1.2 (pedestal top), scale=0.22
            // other shapes: center at BASE_Y, bottom well above pedestal top (y=1.2)
            const float BASE_Y = (ex.shape==3) ? 1.20f : 1.75f;
            const float SCL    = (ex.shape==3) ? 0.22f : 0.38f;

            glm::mat4 m(1.f);
            m=glm::translate(m,ex.pos+glm::vec3(0,BASE_Y,0));

            switch(ex.anim){
            case 0: // Sürekli Y rotasyonu
                m=glm::rotate(m,glm::radians(t*30.f),{0,1,0});
                m=glm::scale(m,glm::vec3(SCL));
                break;
            case 1: // Aşağı-yukarı — platforma GİRMEZ (±0.22m, base=1.75, min bottom≈1.34)
                {
                    float yOff=sinf(t*2.0f)*0.22f;
                    m=glm::translate(m,{0,yOff,0});
                    m=glm::rotate(m,glm::radians(t*12.f),{0,1,0});
                    m=glm::scale(m,glm::vec3(SCL));
                }
                break;
            case 2: // Büyü-küçül
                {
                    float s=SCL+0.18f*sinf(t*1.6f);
                    m=glm::rotate(m,glm::radians(t*15.f),{0,1,0});
                    m=glm::scale(m,glm::vec3(s));
                }
                break;
            case 3: // Yavaş döner (çaydanlık)
                m=glm::rotate(m,glm::radians(t*12.f),{0,1,0});
                m=glm::scale(m,glm::vec3(SCL));
                break;
            }

            switch(ex.shape){
            case 0: draw(cubeVAO,   36,      m,ex.col); break;
            case 1: draw(sphereVAO, sphereN, m,ex.col); break;
            case 2: draw(pyramidVAO,18,      m,ex.col); break;
            case 3: draw(teapotVAO, teapotN, m,ex.col); break;
            }
        }

        // Tablolar
        for(int i=0;i<8;i++){
            auto& p=paintings[i];
            draw(cubeVAO,36,trs(p.pos,{1.70f,1.25f,0.06f},p.rotY),frameCol);
            float sn=sinf(glm::radians(p.rotY)),cs=cosf(glm::radians(p.rotY));
            glm::vec3 off=p.pos+glm::vec3(sn*.04f,0,cs*.04f);
            draw(cubeVAO,36,trs(off,{1.45f,1.00f,0.05f},p.rotY),{},texPaint[i],1.f);
        }

        // Lamba küpleri + tablo spot armatürleri (lightSh: unlit)
        lightSh.use();
        lightSh.setMat4("projection",proj);
        lightSh.setMat4("view",view);
        // Oda point lights
        for(int i=0;i<4;i++){
            lightSh.setVec3("lightColor",lightColors[i]);
            glm::mat4 m=glm::scale(glm::translate(glm::mat4(1.f),lightPos[i]),{.30f,.07f,.30f});
            lightSh.setMat4("model",m);
            glBindVertexArray(cubeVAO);
            glDrawArrays(GL_TRIANGLES,0,36);
        }
        // Tablo spot armatürleri (küçük sıcak-beyaz küp)
        lightSh.setVec3("lightColor",{1.0f,0.96f,0.86f});
        for(int s=0;s<8;s++){
            glm::mat4 m=glm::scale(glm::translate(glm::mat4(1.f),spots[s].pos),{.12f,.06f,.12f});
            lightSh.setMat4("model",m);
            glBindVertexArray(cubeVAO);
            glDrawArrays(GL_TRIANGLES,0,36);
        }

        // ── HUD: tablo ismi ─────────────────────────────────────────────────────
        if(hudAlpha>0.f && hudPainting>=0){
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            float cx=SCR_W*0.5f, cy=62.f;   // ekran üstü ortası
            // Gölge (okunabilirlik için)
            tr.draw(textSh.ID, paintingNames[hudPainting],
                    cx+2.f, cy+2.f, hudAlpha*0.7f, SCR_W, SCR_H, {0.f,0.f,0.f});
            // Asıl metin
            tr.draw(textSh.ID, paintingNames[hudPainting],
                    cx, cy, hudAlpha, SCR_W, SCR_H, {1.f,0.97f,0.80f});
            glDisable(GL_BLEND);
            glEnable(GL_DEPTH_TEST);
        }

        glfwSwapBuffers(win); glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}
