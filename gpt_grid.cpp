// book_real_flip.cpp
// Build: g++ -std=c++17 book_real_flip.cpp -o book_flip -lglfw -ldl -lGL
// Run: ./book_flip

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <iostream>
#include <cmath>
#include <memory>

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 uv;
};

int SCR_W = 1000, SCR_H = 700;

bool startFlip = false;
float progress = 0.0f; // 0..1
float flipSpeed = 1.2f; // seconds for full flip

// page sizes (in world units)
const float PAGE_W = 1.0f;   // half-page width from spine to outer edge
const float PAGE_H = 1.4f;   // page height (centered about 0)
const int MESH_ROWS = 60;
const int MESH_COLS = 60;

GLuint compileShader(GLenum type, const char* src){
    GLuint s = glCreateShader(type);
    glShaderSource(s,1,&src,nullptr);
    glCompileShader(s);
    int ok; char log[1024];
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if(!ok){ glGetShaderInfoLog(s,1024,nullptr,log); std::cerr<<"Shader error: "<<log<<"\n"; }
    return s;
}

// simple gradient texture generator (RGBA)
GLuint createTextureFromColorGradient(int w, int h, glm::vec3 c0, glm::vec3 c1, const std::string &label=""){
    std::vector<unsigned char> data(w*h*3);
    for(int y=0;y<h;y++){
        for(int x=0;x<w;x++){
            float t = (float)y/(h-1);
            int idx = (y*w + x)*3;
            glm::vec3 c = c0*(1.0f-t) + c1*t;
            data[idx+0] = (unsigned char)(glm::clamp(c.r,0.0f,1.0f)*255.0f);
            data[idx+1] = (unsigned char)(glm::clamp(c.g,0.0f,1.0f)*255.0f);
            data[idx+2] = (unsigned char)(glm::clamp(c.b,0.0f,1.0f)*255.0f);
        }
    }
    GLuint tex;
    glGenTextures(1,&tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D,0);
    return tex;
}

// build planar grid (unbent) as base mesh coordinates in local page space
// local coordinates: x from 0 (spine) to +PAGE_W (outer edge), y from -PAGE_H/2 to +PAGE_H/2
void buildBasePageMesh(int rows, int cols, std::vector<Vertex> &outVerts, std::vector<unsigned int> &outIdx){
    outVerts.clear(); outIdx.clear();
    for(int i=0;i<=rows;i++){
        float v = (float)i/rows;
        float y = (v-0.5f)*PAGE_H;
        for(int j=0;j<=cols;j++){
            float u = (float)j/cols;
            float x = u * PAGE_W;
            Vertex vert;
            vert.pos = glm::vec3(x, y, 0.0f);
            vert.normal = glm::vec3(0.0f, 0.0f, 1.0f); // will be updated after bending
            vert.uv = glm::vec2(u, v);
            outVerts.push_back(vert);
        }
    }
    for(int i=0;i<rows;i++){
        for(int j=0;j<cols;j++){
            unsigned int r1 = i*(cols+1);
            unsigned int r2 = (i+1)*(cols+1);
            outIdx.push_back(r1 + j);
            outIdx.push_back(r2 + j);
            outIdx.push_back(r1 + j + 1);

            outIdx.push_back(r1 + j + 1);
            outIdx.push_back(r2 + j);
            outIdx.push_back(r2 + j + 1);
        }
    }
}

// bend page into curled shape with cylinder-like mapping
// param flipT in [0,1], 0 = flat; 1 = fully flipped (wrapped ~pi)
void applyCurlBend(const std::vector<Vertex> &base, std::vector<Vertex> &bent, float flipT, bool flipRightToLeft){
    bent = base;
    // define maximum curling angle (radians) - a little over PI for full flip
    float maxTheta = glm::radians(180.0f) * 1.0f; // 180 deg
    // progression mapping for more natural easing (easeInOut)
    float t = flipT;
    float t_eased = t<0.5f ? 2.0f*t*t : -1.0f + (4.0f-2.0f*t)*t; // simple easeInOut quad
    float theta = maxTheta * t_eased;

    // radius controlling curling tightness
    float R = PAGE_W / (theta==0.0f ? 1.0f : theta); // approximate: arc length ~ R*theta = PAGE_W => R = PAGE_W/theta

    // for flipping right->left, we flip sign on x mapping
    float sign = flipRightToLeft ? -1.0f : 1.0f;

    for(size_t i=0;i<bent.size();++i){
        float u = bent[i].uv.x; // 0..1 across page from spine outward
        float localTheta = theta * u; // 0..theta across the width
        // if theta is tiny, keep nearly flat
        if (theta < 1e-5f){
            bent[i].pos = base[i].pos;
            bent[i].normal = glm::vec3(0.0f,0.0f,1.0f);
            continue;
        }
        // map x to cylinder coordinates
        float x_on_cyl = R * sin(localTheta);
        float z_on_cyl = R * (1.0f - cos(localTheta));
        // place spine at x = 0; outward positive x; flip direction by sign
        float x_world = sign * (x_on_cyl);
        float y_world = base[i].pos.y;
        float z_world = z_on_cyl * (flipRightToLeft ? 1.0f : 1.0f); // keep positive z outward from book

        // move center so spine is at x=0 and outer edge moves accordingly
        // also apply a small translation based on global flip to lift page slightly
        bent[i].pos = glm::vec3(x_world, y_world, z_world);

        // normal approximated from cylinder normal
        glm::vec3 normal = glm::normalize(glm::vec3(cos(localTheta)*sign, 0.0f, sin(localTheta)));
        // but when localTheta near 0, normal should face +z
        if (u < 1e-3f) normal = glm::vec3(0.0f,0.0f,1.0f);
        bent[i].normal = normal;
    }
}

// shaders: choose front/back texture by gl_FrontFacing
const char* vertSrc = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
out vec3 vNormal;
out vec3 vWorldPos;
out vec2 vUV;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main(){
    vec4 world = model * vec4(aPos,1.0);
    vWorldPos = world.xyz;
    vNormal = mat3(transpose(inverse(model))) * aNormal;
    vUV = aUV;
    gl_Position = projection * view * world;
}
)";

const char* fragSrc = R"(
#version 330 core
in vec3 vNormal;
in vec3 vWorldPos;
in vec2 vUV;
out vec4 FragColor;
uniform sampler2D frontTex;
uniform sampler2D backTex;
uniform vec3 lightDir;
uniform float darkenFactor;
void main(){
    vec3 N = normalize(vNormal);
    float diff = max(dot(N, normalize(lightDir)), 0.0);
    vec3 baseColor;
    if(gl_FrontFacing){
        baseColor = texture(frontTex, vUV).rgb;
    } else {
        baseColor = texture(backTex, vec2(1.0 - vUV.x, vUV.y)).rgb * 0.9; // flip u for back
    }
    // simple shading + darken for edge/back
    vec3 color = baseColor * (0.35 + 0.65*diff);
    color *= (1.0 - darkenFactor* (1.0 - diff)); // darken during curling
    FragColor = vec4(color,1.0);
}
)";

void framebuffer_size(GLFWwindow*, int w, int h){ SCR_W=w; SCR_H=h; glViewport(0,0,w,h); }

void mouse_cb(GLFWwindow*, int button, int action, int mods){
    if(button==GLFW_MOUSE_BUTTON_LEFT && action==GLFW_PRESS){
        if(!startFlip){ startFlip = true; progress = 0.0f; }
    }
}

int main(){
    // init
    if(!glfwInit()){ std::cerr<<"GLFW init failed\n"; return -1;}
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* win = glfwCreateWindow(SCR_W, SCR_H, "Realistic Book Flip", nullptr, nullptr);
    if(!win){ std::cerr<<"Window failed\n"; glfwTerminate(); return -1;}
    glfwMakeContextCurrent(win);
    glfwSetFramebufferSizeCallback(win, framebuffer_size);
    glfwSetMouseButtonCallback(win, mouse_cb);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){ std::cerr<<"GLAD failed\n"; return -1; }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE); // we'll rely on front/back for texturing; cull disabled if needed
    glCullFace(GL_BACK);

    // compile shaders
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragSrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs); glDeleteShader(fs);

    // base mesh for a single page (right-side coordinates: x from 0..PAGE_W)
    std::vector<Vertex> baseVerts;
    std::vector<unsigned int> indices;
    buildBasePageMesh(MESH_ROWS, MESH_COLS, baseVerts, indices);

    // buffers - we'll update VBO each frame for bent mesh
    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1,&VAO);
    glGenBuffers(1,&VBO);
    glGenBuffers(1,&EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size()*sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // allocate enough space
    glBufferData(GL_ARRAY_BUFFER, baseVerts.size()*sizeof(Vertex), baseVerts.data(), GL_DYNAMIC_DRAW);

    // layout
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,normal));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    // create simple textures
    GLuint leftTex = createTextureFromColorGradient(512,512, glm::vec3(0.8f,0.9f,1.0f), glm::vec3(0.6f,0.8f,1.0f), "left");
    GLuint rightFrontTex = createTextureFromColorGradient(512,512, glm::vec3(1.0f,0.95f,0.85f), glm::vec3(1.0f,0.9f,0.7f), "rightFront");
    GLuint rightBackTex  = createTextureFromColorGradient(512,512, glm::vec3(0.9f,0.92f,1.0f), glm::vec3(0.7f,0.8f,1.0f), "rightBack");
    GLuint nextFrontTex   = createTextureFromColorGradient(512,512, glm::vec3(0.9f,1.0f,0.9f), glm::vec3(0.6f,1.0f,0.6f), "next");

    // uniforms locs
    glUseProgram(prog);
    GLint loc_model = glGetUniformLocation(prog,"model");
    GLint loc_view = glGetUniformLocation(prog,"view");
    GLint loc_proj = glGetUniformLocation(prog,"projection");
    GLint loc_light = glGetUniformLocation(prog,"lightDir");
    GLint loc_darken = glGetUniformLocation(prog,"darkenFactor");

    // texture units
    glUniform1i(glGetUniformLocation(prog,"frontTex"), 0);
    glUniform1i(glGetUniformLocation(prog,"backTex"), 1);

    // camera
    glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.05f, 2.2f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0,1,0));
    glm::mat4 proj = glm::perspective(glm::radians(35.0f), (float)SCR_W / SCR_H, 0.1f, 10.0f);

    // page transforms: left page is translated to -PAGE_W (left of spine)
    glm::mat4 modelLeft = glm::mat4(1.0f);
    // center left page around spine at x = 0 -> left page is at negative x
    // left page is mirrored in X to orient correctly (it faces +z)
    modelLeft = glm::translate(modelLeft, glm::vec3(-PAGE_W, 0.0f, 0.0f));
    // flip it to face viewer (since base coords are 0..PAGE_W)
    modelLeft = glm::scale(modelLeft, glm::vec3(-1.0f, 1.0f, 1.0f));

    glm::mat4 modelRightBase = glm::mat4(1.0f);
    // right page base sits with spine at x=0; no additional transform

    // vertex buffers for dynamic bent pages
    std::vector<Vertex> bentVerts;
    bentVerts.resize(baseVerts.size());

    double lastTime = glfwGetTime();

    // main loop
    while(!glfwWindowShouldClose(win)){
        double now = glfwGetTime();
        double dt = now - lastTime;
        lastTime = now;

        // animate progress
        if(startFlip){
            progress += (float)(dt * (1.0f/flipSpeed)); // progress per second = 1/flipSpeed
            if(progress >= 1.0f){ progress = 1.0f; startFlip = false; }
        }

        // clear
        glClearColor(0.12f,0.12f,0.14f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(prog);
        // common uniforms
        glUniformMatrix4fv(loc_view, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(loc_proj, 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3f(loc_light, -0.5f, 0.8f, 0.6f);

        // 1) draw left page (static) - map base mesh mirrored as left page
        // compute a flat mesh for left page (mirror base positions)
        std::vector<Vertex> leftVerts = baseVerts;
        for(auto &v : leftVerts){
            // mirror x across spine -> negative side
            v.pos.x = -v.pos.x;
            v.normal = glm::vec3(0.0f,0.0f,1.0f);
            // uv remains same but u=1-u for mirrored read if needed
            v.uv.x = 1.0f - v.uv.x;
        }
        // upload left mesh to VBO (we'll reuse the same VBO but must be careful about draw order)
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, leftVerts.size()*sizeof(Vertex), leftVerts.data());

        // bind textures: front->leftTex, back->leftTex (single color page)
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, leftTex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, leftTex);

        glm::mat4 modelL = modelLeft;
        glUniformMatrix4fv(loc_model, 1, GL_FALSE, glm::value_ptr(modelL));
        glUniform1f(loc_darken, 0.0f);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

        // 2) draw next-page (the one that lies under the flipping page) - flat, right-side
        // Use nextFrontTex as front and nextFrontTex as back slightly darker
        // We'll place it as flat right page
        std::vector<Vertex> nextVerts = baseVerts; // same base coords
        for(auto &v : nextVerts){
            v.normal = glm::vec3(0.0f,0.0f,1.0f);
        }
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, nextVerts.size()*sizeof(Vertex), nextVerts.data());

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, nextFrontTex); // front
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, nextFrontTex); // back (not used but set)

        glm::mat4 modelNext = modelRightBase;
        glUniformMatrix4fv(loc_model, 1, GL_FALSE, glm::value_ptr(modelNext));
        glUniform1f(loc_darken, 0.02f);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

        // 3) draw flipping right page (topmost) — bent mesh computed from progress
        applyCurlBend(baseVerts, bentVerts, progress, true); // true: flip right->left

        // For more realistic visual, we can translate whole page slightly based on progress (lift)
        // Upload bentVerts to VBO
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, bentVerts.size()*sizeof(Vertex), bentVerts.data());

        // bind right page textures
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, rightFrontTex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, rightBackTex);

        // model transform: the bent mesh was computed in right-page local coordinates (spine at x=0)
        glm::mat4 modelRight = glm::mat4(1.0f);
        // small lift translation for dynamics: lift in z a little as page curls
        float lift = 0.05f * (std::sin(progress * 3.14159f)); // small lift mid flip
        modelRight = glm::translate(modelRight, glm::vec3(0.0f, 0.0f, lift));
        glUniformMatrix4fv(loc_model, 1, GL_FALSE, glm::value_ptr(modelRight));
        // compute a darken factor based on curl amount (makes inner folds darker)
        float darken = 0.35f * progress;
        glUniform1f(loc_darken, darken);

        // for correct culling while flipping we want both sides visible — disable culling temporarily
        glDisable(GL_CULL_FACE);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
        glEnable(GL_CULL_FACE);

        // 4) optionally draw book spine or edges - draw a thin rectangle at x = 0 to simulate spine
        // (simple colored quad)
        // ... (omitted for brevity)

        // swap and poll
        glfwSwapBuffers(win);
        glfwPollEvents();

        // when flip finished, rotate textures: make next become current right, and reset progress so user can flip again
        if(!startFlip && progress >= 1.0f){
            // rotate textures: next becomes current right, and generate a new next texture (color alternate)
            GLuint tmp = rightFrontTex;
            rightFrontTex = nextFrontTex;
            nextFrontTex = tmp;
            // optionally change next texture colors to visually show new page
            progress = 0.0f;
            // do not auto-start next flip
        }
    }

    // cleanup
    glDeleteBuffers(1,&VBO);
    glDeleteBuffers(1,&EBO);
    glDeleteVertexArrays(1,&VAO);
    glDeleteProgram(prog);
    glDeleteTextures(1,&leftTex);
    glDeleteTextures(1,&rightFrontTex);
    glDeleteTextures(1,&rightBackTex);
    glDeleteTextures(1,&nextFrontTex);

    glfwTerminate();
    return 0;
}
