#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "../include/stb_image.h"
#include "../include/shader.h"
#include "../include/glm/glm.hpp"
#include "../include/glm/gtc/matrix_transform.hpp"
#include "../include/glm/gtc/type_ptr.hpp"
#include <stdio.h>
#include <vector>

class Grid
{
private:
    int line = 3, row = 3;

public:
    ~Grid();

    struct Vertex
    {
        float x, y;
        float r, g, b;
    };

    std::vector<Vertex> generateGridVertices(int rows, int cols)
    {
        std::vector<Vertex> vertices;
        float xStep = 2.0f / cols;
        float yStep = 2.0f / rows;

        for (int i = 0; i < rows; ++i)
        {
            for (int j = 0; j < cols; ++j)
            {
                float x0 = -1.0f + j * xStep;
                float x1 = x0 + xStep;
                float y0 = -1.0f + i * yStep;
                float y1 = y0 + yStep;

                // 颜色 (随格子变化)
                float r = (float)j / cols;
                float g = (float)i / rows;
                float b = 1.0f - (r + g) * 0.5f;

                // 两个三角形（6 顶点）
                vertices.push_back({x0, y0, r, g, b});
                vertices.push_back({x1, y0, r, g, b});
                vertices.push_back({x0, y1, r, g, b});

                vertices.push_back({x0, y1, r, g, b});
                vertices.push_back({x1, y0, r, g, b});
                vertices.push_back({x1, y1, r, g, b});
            }
        }
        return vertices;
    }

    Shader shader = Shader("triangle/grid_vertex.glsl", "triangle/grid_fragment.glsl");
    unsigned int VAO, VBO;
    std::vector<Vertex> vertices = generateGridVertices(20, 20);

    Grid(){

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(Vertex)));
        glEnableVertexAttribArray(1);
    }

    void draw(float angle){
        glUseProgram(shader.ID);
        shader.setFloat("u_angle", angle);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, vertices.size());
    }
};


Grid::~Grid()
{
}
