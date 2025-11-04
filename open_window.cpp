#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <iostream>
#include "triangle/texture.cpp"
#include "include/light.h"
#include "triangle/Grid.cpp"

void framebuffer_size_callback(GLFWwindow* window, int width, int height){
    glViewport(0, 0, width, height);
    std::cout << "framebuffer_size_callback w = " << width << " h = " << height << std::endl;
 
}

void processInput(GLFWwindow* window, TextureShader* texture){
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS){
        glfwSetWindowShouldClose(window, true);
    }else {
        texture->input(window);
    }
}

float lastX = 400, lastY = 300;
const float sensitivity = 0.1f;
TextureShader *outTexture;
bool firstMouse = true;
float angle = 0.0f;


void mouse_callback(GLFWwindow* window, double xpos, double ypos){
    if(firstMouse){
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
        return;
    }
    if(angle > 3.1415){
        angle = 0.0;
    }
    angle += 0.02;
    std::cout << "mouse_callback xpos = " << xpos << " ypos = " << ypos << " angle = " << angle<< std::endl;
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    xoffset *= sensitivity;
    yoffset *= sensitivity;
    outTexture->mouse(xoffset, yoffset);
}

float fov = 45.0f;
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset){
    fov -= (float)yoffset;
    if(fov < 1.0f)
        fov = 1.0f;
    if(fov > 45.0f)
        fov = 45.0f;
    if(angle > 3.1415){
        angle = 0.0;
    }
    angle += 0.02;
    
    outTexture->scroll(fov);
}

int main(){
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "LearnOpenGL", NULL, NULL);

    if(window == NULL){
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    std::cout << "success window" << std::endl;

    glfwMakeContextCurrent(window);

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glViewport(0, 0, 800, 600);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    // glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);



    TextureShader texture = TextureShader();
    outTexture = &texture;
    Light light = Light();
    Grid grid = Grid();


    while(!glfwWindowShouldClose(window)){
        processInput(window, &texture);
        //render
        //glClearColor is a state-setting funcation
        //glClear is a state-using funcation
        glClearColor(0.5f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // texture.draw();
        // light.draw(texture.view, texture.projection);
        grid.draw(angle);
        //end
        glfwPollEvents();
        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;

}

