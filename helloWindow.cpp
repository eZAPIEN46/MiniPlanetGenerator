#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "modelReader.hpp"
#include "perlinNoise.hpp"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
using namespace std;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);
void drawTriangles(const objData&);
GLuint loadTex(const char* path);


unsigned int VBO,VBOTex,VBOSea; //Vertex Buffer Object
unsigned int VAO,VAOSea; //Vertex Array Object
unsigned int EBO,EBOSea;

//Textures
int width, height, nrChannels;
unsigned char *grassTexData = stbi_load("grass.jpg", &width, &height, &nrChannels, 0);
unsigned char *rockTexData = stbi_load("rock.jpg", &width, &height, &nrChannels, 0);
unsigned char *sandTexData = stbi_load("sand.jpg", &width, &height, &nrChannels, 0);
unsigned char *snowTexData = stbi_load("snow.jpg", &width, &height, &nrChannels, 0);

unsigned int texture;



const char* vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 2) in vec2 aTexCoord;\n"
    "out vec2 TexCoord;\n"
    "out vec3 LocalPos;\n"
    "uniform mat4 model;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "void main()\n"
    "{\n"
    "    LocalPos = aPos;\n"
    "    vec3 dir = normalize(aPos);\n"
    "    float u = atan(dir.z, dir.x) / (2.0 * 3.14159265) + 0.5;\n"
    "    float v = asin(clamp(dir.y, -1.0, 1.0)) / 3.14159265 + 0.5;\n"
    "    TexCoord = vec2(u, v);\n"
    "    gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
    "}\0";

const char* fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec2 TexCoord;\n"
    "in vec3 LocalPos;\n"
    "uniform sampler2D uTexLow;\n"
    "uniform sampler2D uTexMid;\n"
    "uniform sampler2D uTexHigh;\n"
    "uniform sampler2D uTexPeak;\n"
    "uniform float uBaseRadius;\n"
    "uniform float uMaxDisp;\n"
    "void main()\n"
    "{\n"
    "    float r = length(LocalPos);\n"
    "    float minR = uBaseRadius - uMaxDisp;\n"
    "    float maxR = uBaseRadius + uMaxDisp;\n"
    "    float h = clamp((r - minR) / max(maxR - minR, 0.0001), 0.0, 1.0);\n"
    "    if (h < 0.35) {\n"
    "        FragColor = texture(uTexLow, TexCoord);\n"
    "    } else if (h < 0.60) {\n"
    "        FragColor = texture(uTexMid, TexCoord);\n"
    "    } else if (h < 0.80) {\n"
    "        FragColor = texture(uTexHigh, TexCoord);\n"
    "    } else {\n"
    "        FragColor = texture(uTexPeak, TexCoord);\n"
    "    }\n"
    "}\0";

    const char* seaVertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "uniform mat4 model;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
    "}\0";

const char* seaFragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "uniform vec4 uOceanColor;\n"
    "void main()\n"
    "{\n"
    "    FragColor = uOceanColor;\n"
    "}\0";

int main(){
    unsigned int vertexShader,seaVertexShader;
    unsigned int fragmentShader,seaFragmentShader;
    unsigned int shaderProgram,seaShaderProgram;
    unsigned int seed;
    int contSize,detLevel;
    int success;
    char infoLog[512];
    string filename;
    objData obj;
    cout<<"Nivel de detalle (1-3)"<<endl;
    cin>>detLevel;
    if(detLevel==1)
    filename = "sphere.obj";
    else if(detLevel==2)
    filename = "sphere2.obj";
    else if(detLevel==3)
    filename = "sphere3.obj";
    cout<<"Semilla:"<<endl;
    cin>>seed;
    cout<<"Tamaño de continentes: (1 a 5)"<<endl;
    cin>>contSize;
    modelReader_readFile(filename,obj);
    perlinNoise(seed,obj,contSize);

    //GLFW and OPENGL initialization
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    GLFWwindow* window = glfwCreateWindow(800,600, "Hello",NULL,NULL);
    if(window == NULL){
        std::cout << "Failed to create window" << std::endl;
        glfwTerminate();
        
        return -1;
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    //load textures  
    GLuint texSand  = loadTex("sand.jpg");
    GLuint texGrass = loadTex("grass.jpg");
    GLuint texRock  = loadTex("rock.jpg");
    GLuint texSnow  = loadTex("snow.jpg");
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    //Initialization finished
    
    glViewport(0,0,800,600); //Window size
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);


    //Buffer load and configuration ########################################
    
    // Vertex Shader
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    } else {
        std::cout << "Vertex Shader Compiled Successfully" << std::endl;
    }

    // Fragment Shader
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    } else {
        std::cout << "Vertex Shader Compiled Successfully" << std::endl;
    }

    // Shader Program
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    } else {
        std::cout << "Shaders linked successfully to shader program" << std::endl;
    }

    glUseProgram(shaderProgram);
    //Assign each texture 
    glUniform1i(glGetUniformLocation(shaderProgram, "uTexLow"),  0);
    glUniform1i(glGetUniformLocation(shaderProgram, "uTexMid"),  1);
    glUniform1i(glGetUniformLocation(shaderProgram, "uTexHigh"), 2);
    glUniform1i(glGetUniformLocation(shaderProgram, "uTexPeak"), 3);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    
    //ORDER: VAO->VBO->EBO !!!!IMPORTANT!!!!!
    //VAO,VBO and EBO for planet *******************************
    // VAO
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    // VBO
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        obj.vertices.size() * sizeof(float),
        obj.vertices.data(),
        GL_STATIC_DRAW
    );
    //vertex position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

     // VBO
    glGenBuffers(1, &VBOTex);
    glBindBuffer(GL_ARRAY_BUFFER, VBOTex);
    glBufferData(
        GL_ARRAY_BUFFER,
        obj.vertexTexCord.size() * sizeof(float),
        obj.vertexTexCord.data(),
        GL_STATIC_DRAW
    );
    //texture coord attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(2);
    
    //EBO
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        obj.faceIndices.size() * sizeof(unsigned int),
        obj.faceIndices.data(),
        GL_STATIC_DRAW
    );
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    

    //SEA!!
    seaVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(seaVertexShader, 1, &seaVertexShaderSource, NULL);
    glCompileShader(seaVertexShader);

    glGetShaderiv(seaVertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(seaVertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    } else {
        std::cout << "Sea Vertex Shader Compiled Successfully" << std::endl;
    }

    // Fragment Shader
    seaFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(seaFragmentShader, 1, &seaFragmentShaderSource, NULL);
    glCompileShader(seaFragmentShader);

    glGetShaderiv(seaFragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(seaFragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    } else {
        std::cout << "Fragment Shader Compiled Successfully" << std::endl;
    }

    // Shader Program
    seaShaderProgram = glCreateProgram();
    glAttachShader(seaShaderProgram, seaVertexShader);
    glAttachShader(seaShaderProgram, seaFragmentShader);
    glLinkProgram(seaShaderProgram);

    glGetProgramiv(seaShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    } else {
        std::cout << "Shaders linked successfully to shader program" << std::endl;
    }

    glUseProgram(seaShaderProgram);
    glDeleteShader(seaVertexShader);
    glDeleteShader(seaFragmentShader);
    //VAO,VBO and EBO for sea **********************************************
    objData seaObj;
    modelReader_readFile(filename,seaObj);
    glGenVertexArrays(1, &VAOSea);
    glBindVertexArray(VAOSea);

    // VBO
    glGenBuffers(1, &VBOSea);
    glBindBuffer(GL_ARRAY_BUFFER, VBOSea);
    glBufferData(
        GL_ARRAY_BUFFER,
        seaObj.vertices.size() * sizeof(float),
        seaObj.vertices.data(),
        GL_STATIC_DRAW
    );
    //vertex position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    
    //EBO
    glGenBuffers(1, &EBOSea);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBOSea);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        seaObj.faceIndices.size() * sizeof(unsigned int),
        seaObj.faceIndices.data(),
        GL_STATIC_DRAW
    );
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);



    //Render Loop //Each iteration is a new frame
    while(!glfwWindowShouldClose(window)){
        processInput(window);

        glClearColor(0.0f, 0.05f, 0.25f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        glm::mat4 model      = glm::mat4(1.0f);
        glm::mat4 view       = glm::mat4(1.0f);
        glm::mat4 projection = glm::mat4(1.0f);

        // Model Rotation
        model = glm::rotate(model, (float)glfwGetTime() * glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model,glm::vec3(1.0f,1.0f,1.0f));
        view  = glm::translate(view, glm::vec3(0.0f, 0.0f, -5.3f));
        projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);

        unsigned int modelLoc      = glGetUniformLocation(shaderProgram, "model");
        unsigned int viewLoc       = glGetUniformLocation(shaderProgram, "view");
        unsigned int projectionLoc = glGetUniformLocation(shaderProgram, "projection");

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texSand);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texGrass);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, texRock);

        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, texSnow);
        glUniform1f(glGetUniformLocation(shaderProgram, "uBaseRadius"), 1.0f);
        glUniform1f(glGetUniformLocation(shaderProgram, "uMaxDisp"),    0.15f);
        drawTriangles(obj);
        glBindVertexArray(0);
        /*
        //camera view and transformation
        glm::mat4 view = glm::mat4(1.0f);
        float radius = 10.0f;
        view = glm::lookAt(
        glm::vec3(camX,0.0f,camZ),
        glm::vec3(0.0f,0.0f,0.0f),
        glm::vec3(0.0f,1.0f,0.0f)
        );
        */
       glUseProgram(seaShaderProgram);
        glm::mat4 seaModel = glm::mat4(1.0f);
        seaModel = glm::rotate(seaModel, (float)glfwGetTime() * glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        seaModel = glm::scale(seaModel, glm::vec3(1.0f, 1.0f, 1.0f)); // ~0.98 del planeta escalado a 0.1

        glUniformMatrix4fv(glGetUniformLocation(seaShaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(seaModel));
        glUniformMatrix4fv(glGetUniformLocation(seaShaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(seaShaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform4f(glGetUniformLocation(seaShaderProgram, "uOceanColor"), 0.05f, 0.40f, 0.85f, 0.60f);

        glBindVertexArray(VAOSea);
        glDrawElements(GL_TRIANGLES,
                    static_cast<GLsizei>(seaObj.faceIndices.size()),
                    GL_UNSIGNED_INT,
                    (void*)0);
        glBindVertexArray(0);
        glfwSwapBuffers(window);
        glfwPollEvents();
       
    }
    //Cleaning hehe
    glDeleteBuffers(1,&EBO);
    glDeleteVertexArrays(1,&VAO);
    glDeleteBuffers(1,&VBO);
    glDeleteBuffers(1,&VBOTex);
    glDeleteProgram(shaderProgram);
    glDeleteBuffers(1, &EBOSea);
    glDeleteVertexArrays(1, &VAOSea);
    glDeleteBuffers(1, &VBOSea);
    glDeleteProgram(seaShaderProgram);
    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height){
        glViewport(0,0,width,height);
    }

void processInput(GLFWwindow *window){
    if(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window,true);
}

void drawTriangles(const objData& obj){
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES,static_cast<GLsizei>(obj.faceIndices.size()),GL_UNSIGNED_INT,(void*)0
    );
}

GLuint loadTex(const char* path) {
    int w = 0, h = 0, ch = 0;
    unsigned char* texData = stbi_load(path, &w, &h, &ch, 0);
    if (!texData) {
        std::cout << "Failed to load texture: " << path << std::endl;
        return 0;
    }
    GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, texData);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(texData);
    return id;
}

