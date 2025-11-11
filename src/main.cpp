#include "glad.h"
#include "glfw3.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "glm/glm/glm.hpp"
#include "glm/glm/gtc/matrix_transform.hpp"
#include "glm/glm/gtc/type_ptr.hpp"
#include "shader_m.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

const unsigned int WIDTH = 800, HEIGHT = 600;

struct Block {
    glm::vec2 pos;
    glm::vec2 size;
    float speed;
};

struct Basket {
    glm::vec2 pos;
    glm::vec2 size;
    float speed;
};

const char* vsSrc = R"(
#version 330 core
layout(location=0) in vec2 aPos;
uniform mat4 uModel;
uniform mat4 uProj;
void main() {
    gl_Position = uProj * uModel * vec4(aPos,0.0,1.0);
}
)";

const char* fsSrc = R"(
#version 330 core
out vec4 FragColor;
uniform vec3 uColor;
void main() {
    FragColor = vec4(uColor,1.0);
}
)";

unsigned int makeShader(unsigned int type, const char* src){
    unsigned int s=glCreateShader(type);
    glShaderSource(s,1,&src,nullptr);
    glCompileShader(s);
    int ok; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){ char log[512]; glGetShaderInfoLog(s,512,nullptr,log);
        std::cerr<<"Shader error:\n"<<log<<std::endl; }
    return s;
}

unsigned int makeProgram(const char* vs,const char* fs){
    unsigned int v=makeShader(GL_VERTEX_SHADER,vs);
    unsigned int f=makeShader(GL_FRAGMENT_SHADER,fs);
    unsigned int p=glCreateProgram();
    glAttachShader(p,v); glAttachShader(p,f);
    glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

int main(){
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* win=glfwCreateWindow(WIDTH,HEIGHT,"Catch the Blocks",NULL,NULL);
    glfwMakeContextCurrent(win);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    unsigned int shader=makeProgram(vsSrc,fsSrc);
    glUseProgram(shader);

    float quad[]={
        -0.5f,-0.5f,
         0.5f,-0.5f,
         0.5f, 0.5f,
        -0.5f,-0.5f,
         0.5f, 0.5f,
        -0.5f, 0.5f
    };
    unsigned int vao,vbo;
    glGenVertexArrays(1,&vao);
    glGenBuffers(1,&vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STATIC_DRAW);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,2*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);

    glm::mat4 proj = glm::ortho(0.0f,(float)WIDTH,0.0f,(float)HEIGHT,-1.0f,1.0f);
    int locProj=glGetUniformLocation(shader,"uProj");
    int locModel=glGetUniformLocation(shader,"uModel");
    int locColor=glGetUniformLocation(shader,"uColor");
    glUniformMatrix4fv(locProj,1,GL_FALSE,&proj[0][0]);

    Basket basket{{WIDTH/2.0f,50.0f},{100.0f,20.0f},400.0f};
    Block block{{(float)(rand()%WIDTH),HEIGHT},{30.0f,30.0f},200.0f};

    int score=0;
    std::srand(std::time(nullptr));
    float last=glfwGetTime();

    while(!glfwWindowShouldClose(win)){
        float now=glfwGetTime();
        float dt=now-last; last=now;

        // input
        if(glfwGetKey(win,GLFW_KEY_LEFT)==GLFW_PRESS) basket.pos.x -= basket.speed*dt;
        if(glfwGetKey(win,GLFW_KEY_RIGHT)==GLFW_PRESS) basket.pos.x += basket.speed*dt;
        basket.pos.x = glm::clamp(basket.pos.x, basket.size.x/2, WIDTH - basket.size.x/2);

        // update block
        block.pos.y -= block.speed*dt;
        if(block.pos.y < 0){
            // missed
            block.pos = glm::vec2(rand()% (WIDTH-50), HEIGHT);
            score -= 1;
            std::cout<<"Missed! Score: "<<score<<std::endl;
        }

        // collision
        float bx1=basket.pos.x - basket.size.x/2;
        float bx2=basket.pos.x + basket.size.x/2;
        float by1=basket.pos.y - basket.size.y/2;
        float by2=basket.pos.y + basket.size.y/2;

        float ox1=block.pos.x - block.size.x/2;
        float ox2=block.pos.x + block.size.x/2;
        float oy1=block.pos.y - block.size.y/2;
        float oy2=block.pos.y + block.size.y/2;

        bool overlap = (bx1<ox2 && bx2>ox1 && by1<oy2 && by2>oy1);
        if(overlap){
            score += 1;
            std::cout<<"Caught! Score: "<<score<<std::endl;
            block.pos = glm::vec2(rand()% (WIDTH-50), HEIGHT);
        }

        // render
        glClearColor(0.1f,0.1f,0.15f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shader);
        glBindVertexArray(vao);

        // draw basket
        glm::mat4 model=glm::mat4(1.0f);
        model=glm::translate(model,glm::vec3(basket.pos,0.0f));
        model=glm::scale(model,glm::vec3(basket.size,1.0f));
        glUniformMatrix4fv(locModel,1,GL_FALSE,&model[0][0]);
        glUniform3f(locColor,0.2f,0.8f,1.0f);
        glDrawArrays(GL_TRIANGLES,0,6);

        // draw block
        model=glm::mat4(1.0f);
        model=glm::translate(model,glm::vec3(block.pos,0.0f));
        model=glm::scale(model,glm::vec3(block.size,1.0f));
        glUniformMatrix4fv(locModel,1,GL_FALSE,&model[0][0]);
        glUniform3f(locColor,1.0f,0.4f,0.3f);
        glDrawArrays(GL_TRIANGLES,0,6);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}