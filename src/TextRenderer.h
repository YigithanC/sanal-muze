#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb/stb_truetype.h>
#include <string>
#include <vector>
#include <cstdio>

struct TextRenderer {
    static constexpr int AW=512, AH=512;
    stbtt_bakedchar cd[96];          // ASCII 32-127
    GLuint fontTex=0, vao=0, vbo=0;
    bool ready=false;

    bool init(const char* fontPath, float sizePx=46.f){
        FILE* f=fopen(fontPath,"rb");
        if(!f) return false;
        fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET);
        std::vector<unsigned char> buf((size_t)n);
        fread(buf.data(),1,(size_t)n,f); fclose(f);

        std::vector<unsigned char> bmp(AW*AH,0);
        stbtt_BakeFontBitmap(buf.data(),0,sizePx,bmp.data(),AW,AH,32,96,cd);

        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glGenTextures(1,&fontTex);
        glBindTexture(GL_TEXTURE_2D,fontTex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RED,AW,AH,0,GL_RED,GL_UNSIGNED_BYTE,bmp.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);

        glGenVertexArrays(1,&vao);
        glGenBuffers(1,&vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,sizeof(float)*6*4,nullptr,GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
        ready=true;
        return true;
    }

    // Yazının piksel genişliği (x=0'dan itibaren)
    float measureWidth(const std::string& s){
        float x=0.f,y=0.f;
        for(unsigned char c:s){
            if(c<32||c>127) continue;
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(cd,AW,AH,c-32,&x,&y,&q,0);
        }
        return x;
    }

    // cx,cy = ekran koordinatı (y aşağı, 0=üst)
    // rgb   = yazı rengi
    void draw(GLuint prog, const std::string& s,
              float cx, float cy, float alpha,
              int sw, int sh,
              glm::vec3 rgb={1.f,1.f,1.f}){
        if(!ready||alpha<=0.f||s.empty()) return;

        glUseProgram(prog);
        glm::mat4 pr=glm::ortho(0.f,(float)sw,(float)sh,0.f);
        glUniformMatrix4fv(glGetUniformLocation(prog,"proj"),1,GL_FALSE,glm::value_ptr(pr));
        glUniform4f(glGetUniformLocation(prog,"col"),rgb.r,rgb.g,rgb.b,alpha);
        glUniform1i(glGetUniformLocation(prog,"fontTex"),0);

        float startX=cx-measureWidth(s)*0.5f;
        float x=0.f,y=0.f;

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,fontTex);
        glBindVertexArray(vao);

        for(unsigned char c:s){
            if(c<32||c>127) continue;
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(cd,AW,AH,c-32,&x,&y,&q,0);
            float v[6][4]={
                {startX+q.x0, cy+q.y0, q.s0,q.t0},
                {startX+q.x1, cy+q.y0, q.s1,q.t0},
                {startX+q.x1, cy+q.y1, q.s1,q.t1},
                {startX+q.x0, cy+q.y0, q.s0,q.t0},
                {startX+q.x1, cy+q.y1, q.s1,q.t1},
                {startX+q.x0, cy+q.y1, q.s0,q.t1},
            };
            glBindBuffer(GL_ARRAY_BUFFER,vbo);
            glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(v),v);
            glDrawArrays(GL_TRIANGLES,0,6);
        }
        glBindVertexArray(0);
    }
};
