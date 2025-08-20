//Normalized Device Coordinates (NDC)
//vertex buffer objects (VBO),memory on the GPU where we store the vertex data,
//can send large batches of data all at once to the graphics card

//VAO (vertex array object):only have to make those calls once,All the state we just set is stored inside the VAO

//EBO (element buffer objects)：stores indices that OpenGL uses to decide what vertices to draw

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

unsigned int createProgram();

unsigned int EBO;
unsigned int VBO;

//VAO that stores our vertex attribute configuration and which VBO to use
unsigned int VAO;

unsigned int triangleProgram(){
    float vertices[] = {
        0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f,
        0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f,
        -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f,
    };

    unsigned int indices[] = {
        0, 1, 2,
    };


    //first param: how many ob we want to generate and stores them in a unsigned int array given as its second argument
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    /**
     * copy user-defined data into the currently bound buffer
     * GL_STREAM_DRAW: the data is set only once and used by the GPU at most a few times.
     * GL_STATIC_DRAW: the data is set only once and used many times.
     * GL_DYNAMIC_DRAW: the data is changed a lot and used many times.
     */
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);


    /**
     * link vertex attributes
     * The first parameter specifies which vertex attribute we want to configure. Remember that we specified the location of the position vertex attribute in the vertex shader with layout (location = 0). This sets the location of the vertex attribute to 0 and since we want to pass data to this vertex attribute, we pass in 0.
     * The next argument specifies the size of the vertex attribute. The vertex attribute is a vec3 so it is composed of 3 values.
     * The third argument specifies the type of the data which is GL_FLOAT (a vec* in GLSL consists of floating point values).
     * The next argument specifies if we want the data to be normalized. If we're inputting integer data types (int, byte) and we've set this to GL_TRUE, the integer data is normalized to 0 (or -1 for signed data) and 1 when converted to float. This is not relevant for us so we'll leave this at GL_FALSE.
     * The fifth argument is known as the stride and tells us the space between consecutive vertex attributes. Since the next set of position data is located exactly 3 times the size of a float away we specify that value as the stride. Note that since we know that the array is tightly packed (there is no space between the next vertex attribute value) we could've also specified the stride as 0 to let OpenGL determine the stride (this only works when values are tightly packed). Whenever we have more vertex attributes we have to carefully define the spacing between each vertex attribute but we'll get to see more examples of that later on.
     * The last parameter is of type void* and thus requires that weird cast. This is the offset of where the position data begins in the buffer. Since the position data is at the start of the data array this value is just 0. We will explore this parameter in more detail later on
     */
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int shaderProgram = createProgram();

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);



    return shaderProgram;
}

void dynamicColor(unsigned int program){
    // float time = glfwGetTime();
    // float green = (sin(time) / 2.0f) + 0.5f;
    // float red = (cos(time) / 2.0f) + 0.5f;
    // int colorLocation = glGetUniformLocation(program, "outColor");
    // glUseProgram(program);
    // glUniform4f(colorLocation, red, green, 0.0f, 1.0f);
}

void draw(unsigned int shaderProgram){
    glUseProgram(shaderProgram);

    glBindVertexArray(VAO);
    
    //This means we have to bind the corresponding EBO each time we want to render an object with indices which again is a bit cumbersome. It just so happens that a vertex array object also keeps track of element buffer object bindings.
    // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    //The last argument allows us to specify an offset in the EBO
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    dynamicColor(shaderProgram);
    // glBindVertexArray(0);
}

unsigned int createProgram(){
    //create shader
    unsigned int vertexShader;
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    const char* vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec3 aColor;\n"
    "out vec3 outColor;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
    "   outColor = aColor;\n"

    "}\0";
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    int success;
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    std::cout << "SHADER::VERTEX success = " << success << std::endl;
    if(!success){
        char infoLog[512];
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader;
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    const char* fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec3 outColor;\n"
    "void main()\n" 
    "{\n"
    "   FragColor = vec4(outColor, 1.0);\n"
    "}\n\0";
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    std::cout << "SHADER::FRAGMENT success = " << success << std::endl;

    if(!success){
        char infoLog[512];
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    //program
    unsigned int shaderProgram;
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    std::cout << "SHADER::PROGRAM success = " << success << std::endl;

    if(!success){
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return shaderProgram;

}