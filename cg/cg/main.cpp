#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include"Shader.h"
#include<glm/glm.hpp>
#include<vector>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>
#include"Camera.h"

#define ERROR_LOG(ErrorMessage) glfwTerminate();std::cout<<ErrorMessage<<std::endl; return -1;

GLfloat deltaTime = 0.0f, lastTime = 0.0f;
glm::mat4 transform = glm::mat4(1.0f);
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));

//Updated version
bool keys[1024] = { false };
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mode);
void Move();

// Particle system globals
const int NUM_PARTICLES = 2000000;
const int PARTICLE_SIZE = 16; // 4 vec4s (position, velocity, color, lifetime+padding)
GLuint particleSSBO;
GLuint particleVAO;

static void CreateParticleSystem()
{
    // Initialize particle data as raw floats matching shader layout
    std::vector<float> particleData(NUM_PARTICLES * PARTICLE_SIZE);
    
    for (int i = 0; i < NUM_PARTICLES; i++) {
        int offset = i * PARTICLE_SIZE;
        float angle = i * 0.1f;
        float radius = (i % 100) * 0.01f;
        
        // Position (vec4)
        particleData[offset + 0] = cos(angle) * radius * 0.1f;
        particleData[offset + 1] = sin(angle) * radius * 0.1f;
        particleData[offset + 2] = 0.0f;
        particleData[offset + 3] = 1.0f;
        
        // Velocity (vec4)
        particleData[offset + 4] = cos(angle) * 0.5f;
        particleData[offset + 5] = sin(angle) * 0.5f + 1.0f;
        particleData[offset + 6] = sin(angle * 2.0f) * 0.2f;
        particleData[offset + 7] = 0.0f;
        
        // Color (vec4) - Gorgeous multi-spectrum rainbow
        float hue = fmod(angle * 0.3f, 6.28318f);
        float colorPhase = i * 0.001f;
        particleData[offset + 8] = (sin(hue * 2.1f + colorPhase) * 0.5f + 0.5f) * 0.85f + 0.15f;
        particleData[offset + 9] = (sin(hue * 1.8f + colorPhase + 2.094f) * 0.5f + 0.5f) * 0.8f + 0.2f;
        particleData[offset + 10] = (sin(hue * 1.4f + colorPhase + 4.189f) * 0.5f + 0.5f) * 0.9f + 0.1f;
        particleData[offset + 11] = 1.0f;
        
        // Lifetime + padding (vec4)
        particleData[offset + 12] = 3.0f + (i % 40) * 0.05f;
        particleData[offset + 13] = 0.0f; // padding1
        particleData[offset + 14] = 0.0f; // padding2
        particleData[offset + 15] = 0.0f; // padding3
    }

    // Create SSBO
    glGenBuffers(1, &particleSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, particleSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, particleData.size() * sizeof(float), particleData.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particleSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    // Create VAO for particle rendering
    glGenVertexArrays(1, &particleVAO);
    glBindVertexArray(particleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, particleSSBO);

    // Position attribute (vec4) - offset 0
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, PARTICLE_SIZE * sizeof(float), (GLvoid*)0);
    glEnableVertexAttribArray(0);
    
    // Color attribute (vec4) - offset 8 floats (position + velocity)
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, PARTICLE_SIZE * sizeof(float), (GLvoid*)(8 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}
int screenWidth, screenHeight;
static void SetViewport(GLFWwindow* window)
{
    //int screenwidth, screenheight;
    glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
    glViewport(0, 0, screenWidth, screenHeight);
}

static void Render(Shader& shader) //(GLuint &ShaderProgram)
{
    shader.UseProgram(); // Updated
    glm::mat4 view = camera.GetViewMatrix();
    shader.SetMatrix4fv("view", view);
    glm::mat4 projection = glm::perspective(glm::radians(60.0f), static_cast<GLfloat>(screenWidth) / static_cast<GLfloat>(screenHeight), 0.1f, 100.0f);
    shader.SetMatrix4fv("projection", projection);

    // PARTICLE RENDERING - Added to teacher's render function
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    
    // Render particles as points
    glm::mat4 particleTransform = glm::mat4(1.0f);
    shader.SetMatrix4fv("transform", particleTransform);
    
    glBindVertexArray(particleVAO);
    glDrawArrays(GL_POINTS, 0, NUM_PARTICLES);
    glBindVertexArray(0);
    
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // for mac
#endif
    GLFWwindow* window = glfwCreateWindow(800, 600, "OpenGL Tutorial", NULL, NULL);
    if (window == NULL) { ERROR_LOG("Failed to create GLFW window") }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyCallback);
    if (GLEW_OK != glewInit()) { ERROR_LOG("Failed to create GLFW widnow") }
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE); // Enable point size control

    Shader shader = Shader("res/shaders/core.vs", "res/shaders/core.fs", "res/shaders/particle.comp"); 

    // Initialize particle system
    CreateParticleSystem();

    while (!glfwWindowShouldClose(window))
    {
        GLfloat currentTime = glfwGetTime();
        deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        SetViewport(window);
        glfwPollEvents();
        Move();

        // UPDATE PARTICLES WITH COMPUTE SHADER
        shader.UseComputeProgram();
        shader.SetComputeFloat("deltaTime", deltaTime);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particleSSBO);
        glDispatchCompute((NUM_PARTICLES + 255) / 256, 1, 1);
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);

        glClearColor(0.01f, 0.01f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Render particles
        Render(shader);

        glfwSwapBuffers(window);
    }

    // Cleanup
    glDeleteBuffers(1, &particleSSBO);
    glDeleteVertexArrays(1, &particleVAO);

    return 1;
}
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }
    if (key >= 0 && key < 1024)
    {
        if (action == GLFW_PRESS) {
            keys[key] = true;
        }
        else if (action == GLFW_RELEASE) {
            keys[key] = false;
        }
    }
}
void Move()
{
    if (keys[GLFW_KEY_W] || keys[GLFW_KEY_UP]) {
        // forward
        camera.ProcessKeyboard(Camera_Movement::FORWARD, deltaTime);
    }
    if (keys[GLFW_KEY_S] || keys[GLFW_KEY_DOWN]) {
        // backward
        camera.ProcessKeyboard(Camera_Movement::BACKWARD, deltaTime);
    }
    if (keys[GLFW_KEY_A] || keys[GLFW_KEY_LEFT]) {
        // left
        camera.ProcessKeyboard(Camera_Movement::LEFT, deltaTime);
    }
    if (keys[GLFW_KEY_D] || keys[GLFW_KEY_RIGHT]) {
        // right
        camera.ProcessKeyboard(Camera_Movement::RIGHT, deltaTime);
    }
}