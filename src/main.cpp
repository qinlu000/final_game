#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <cstdio> // For snprintf

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"
#include "Camera.h"
#include "Geometry.h"
#include "Tank.h"
#include "Enemy.h"

#include <iostream>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
void InitBloomFBOs(int width, int height);

// settings
unsigned int SCR_WIDTH = 1200;
unsigned int SCR_HEIGHT = 800;
bool g_Resized = false;

// camera
Camera camera(glm::vec3(0.0f, 5.0f, 10.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Global FBOs for resizing
unsigned int hdrFBO = 0;
unsigned int colorBuffers[2] = {0, 0};
unsigned int rboDepth = 0;
unsigned int pingpongFBO[2] = {0, 0};
unsigned int pingpongColorbuffers[2] = {0, 0};

void InitBloomFBOs(int width, int height) {
    // 1. Delete if existing
    if (hdrFBO != 0) {
        glDeleteFramebuffers(1, &hdrFBO);
        glDeleteTextures(2, colorBuffers);
        glDeleteRenderbuffers(1, &rboDepth);
        glDeleteFramebuffers(2, pingpongFBO);
        glDeleteTextures(2, pingpongColorbuffers);
    }

    // 2. Create HDR FBO
    glGenFramebuffers(1, &hdrFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
    
    glGenTextures(2, colorBuffers);
    for (unsigned int i = 0; i < 2; i++)
    {
        glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, colorBuffers[i], 0);
    }
    
    glGenRenderbuffers(1, &rboDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, rboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rboDepth);
    
    unsigned int attachments[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    glDrawBuffers(2, attachments);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "Framebuffer not complete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // 3. Create Ping-Pong FBOs
    glGenFramebuffers(2, pingpongFBO);
    glGenTextures(2, pingpongColorbuffers);
    for (unsigned int i = 0; i < 2; i++)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
        glBindTexture(GL_TEXTURE_2D, pingpongColorbuffers[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pingpongColorbuffers[i], 0);
    }
}

int main()
{
    // glfw: initialize and configure
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Neon Tank Arena - WASD to Move, Mouse to Look, IJKL to Aim Turret", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    Shader lightingShader("assets/shaders/lighting.vs", "assets/shaders/lighting.fs");

    Tank playerTank;
    std::vector<Enemy*> enemies;
    enemies.push_back(new Enemy(glm::vec3(10.0f, 0.0f, -10.0f)));
    enemies.push_back(new Enemy(glm::vec3(-10.0f, 0.0f, -15.0f)));
    enemies.push_back(new Enemy(glm::vec3(0.0f, 0.0f, -25.0f)));
    enemies.push_back(new Enemy(glm::vec3(15.0f, 0.0f, 10.0f)));

    // Shadow Map FBO (Fixed size, high res)
    unsigned int depthMapFBO;
    glGenFramebuffers(1, &depthMapFBO);
    const unsigned int SHADOW_WIDTH = 2048, SHADOW_HEIGHT = 2048;
    unsigned int depthMap;
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0, 1.0, 1.0, 1.0 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Initialize Bloom FBOs
    InitBloomFBOs(SCR_WIDTH, SCR_HEIGHT);

    Shader shaderBlur("assets/shaders/screen.vs", "assets/shaders/blur.fs");
    Shader shaderBloomFinal("assets/shaders/screen.vs", "assets/shaders/final.fs");
    Shader simpleDepthShader("assets/shaders/depth.vs", "assets/shaders/depth.fs");

    shaderBlur.use();
    shaderBlur.setInt("image", 0);
    shaderBloomFinal.use();
    shaderBloomFinal.setInt("scene", 0);
    shaderBloomFinal.setInt("bloomBlur", 1);
    shaderBloomFinal.setFloat("exposure", 1.0f); 

    lightingShader.use();
    lightingShader.setInt("shadowMap", 5);

    unsigned int quadVAO = 0;
    unsigned int quadVBO;
    float quadVertices[] = {
        -1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
         1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
    };
    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    // Optimization: Pre-allocate string buffer for lights
    char uniformName[64];

    while (!glfwWindowShouldClose(window))
    {
        // Handle Resize
        if (g_Resized) {
            InitBloomFBOs(SCR_WIDTH, SCR_HEIGHT);
            g_Resized = false;
        }

        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);
        playerTank.ProcessKeyboard(window, deltaTime);
        playerTank.Update(deltaTime); 

        for (auto enemy : enemies) {
            enemy->Update(playerTank.Root->Position, deltaTime);
            
            for (auto p : enemy->Projectiles) {
                if (p->IsActive) {
                    float dist = glm::length(p->Object->Position - playerTank.Root->Position);
                    if (dist < 2.0f) {
                        playerTank.TakeDamage(10);
                        p->IsActive = false;
                        std::cout << "Player Hit! Health: " << playerTank.Health << std::endl;
                    }
                }
            }

            for (auto p : playerTank.Projectiles) {
                if (p->IsActive && enemy->CheckCollision(p->Object->Position)) {
                    enemy->TakeDamage(1.0f);
                    p->IsActive = false;
                }
            }
        }
        
        if (playerTank.Health <= 0) {
            std::cout << "GAME OVER" << std::endl;
            glfwSetWindowShouldClose(window, true);
        }

        glm::mat4 lightProjection, lightView;
        glm::mat4 lightSpaceMatrix;
        float near_plane = 1.0f, far_plane = 50.0f;
        glm::vec3 lightPos = playerTank.Root->Position + glm::vec3(5.0f, 20.0f, 5.0f); 
        
        lightProjection = glm::ortho(-40.0f, 40.0f, -40.0f, 40.0f, near_plane, far_plane);
        lightView = glm::lookAt(lightPos, lightPos + glm::vec3(-0.2f, -1.0f, -0.3f), glm::vec3(0.0, 1.0, 0.0));
        lightSpaceMatrix = lightProjection * lightView;
        
        simpleDepthShader.use();
        simpleDepthShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);

        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
        glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
            glClear(GL_DEPTH_BUFFER_BIT);
            playerTank.Draw(simpleDepthShader);
            for(auto enemy : enemies) enemy->Draw(simpleDepthShader);
            Geometry::renderPlane();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

        glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        lightingShader.use();
        lightingShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, depthMap);
        
        lightingShader.setVec3("viewPos", camera.Position);
        lightingShader.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
        lightingShader.setVec3("dirLight.ambient", 0.05f, 0.05f, 0.05f);
        lightingShader.setVec3("dirLight.diffuse", 0.2f, 0.2f, 0.2f); 
        lightingShader.setVec3("dirLight.specular", 0.5f, 0.5f, 0.5f);

        int activeLights = 0;
        int maxLights = 16;
        
        // Player Projectile Lights (Optimized strings)
        for(int i=0; i < playerTank.Projectiles.size() && activeLights < maxLights; i++) {
            Projectile* p = playerTank.Projectiles[i];
            if(p->IsActive) {
                snprintf(uniformName, sizeof(uniformName), "pointLights[%d].position", activeLights);
                lightingShader.setVec3(uniformName, p->Object->Position);
                
                snprintf(uniformName, sizeof(uniformName), "pointLights[%d].ambient", activeLights);
                lightingShader.setVec3(uniformName, 0.1f, 0.0f, 0.0f);
                
                snprintf(uniformName, sizeof(uniformName), "pointLights[%d].diffuse", activeLights);
                lightingShader.setVec3(uniformName, 0.8f, 0.0f, 0.0f);
                
                snprintf(uniformName, sizeof(uniformName), "pointLights[%d].specular", activeLights);
                lightingShader.setVec3(uniformName, 1.0f, 0.0f, 0.0f);
                
                snprintf(uniformName, sizeof(uniformName), "pointLights[%d].constant", activeLights);
                lightingShader.setFloat(uniformName, 1.0f);
                
                snprintf(uniformName, sizeof(uniformName), "pointLights[%d].linear", activeLights);
                lightingShader.setFloat(uniformName, 0.09f);
                
                snprintf(uniformName, sizeof(uniformName), "pointLights[%d].quadratic", activeLights);
                lightingShader.setFloat(uniformName, 0.032f);
                
                activeLights++;
            }
        }
        
        // Enemy Projectile Lights
        for(auto enemy : enemies) {
             if(activeLights >= maxLights) break;
             for(auto p : enemy->Projectiles) {
                if(p->IsActive && activeLights < maxLights) {
                    snprintf(uniformName, sizeof(uniformName), "pointLights[%d].position", activeLights);
                    lightingShader.setVec3(uniformName, p->Object->Position);
                    
                    snprintf(uniformName, sizeof(uniformName), "pointLights[%d].ambient", activeLights);
                    lightingShader.setVec3(uniformName, 0.1f, 0.05f, 0.0f);
                    
                    snprintf(uniformName, sizeof(uniformName), "pointLights[%d].diffuse", activeLights);
                    lightingShader.setVec3(uniformName, 0.8f, 0.4f, 0.0f); 
                    
                    snprintf(uniformName, sizeof(uniformName), "pointLights[%d].specular", activeLights);
                    lightingShader.setVec3(uniformName, 1.0f, 0.5f, 0.0f);
                    
                    snprintf(uniformName, sizeof(uniformName), "pointLights[%d].constant", activeLights);
                    lightingShader.setFloat(uniformName, 1.0f);
                    
                    snprintf(uniformName, sizeof(uniformName), "pointLights[%d].linear", activeLights);
                    lightingShader.setFloat(uniformName, 0.09f);
                    
                    snprintf(uniformName, sizeof(uniformName), "pointLights[%d].quadratic", activeLights);
                    lightingShader.setFloat(uniformName, 0.032f);
                    
                    activeLights++;
                }
             }
        }
        
        lightingShader.setInt("activePointLights", activeLights);

        glm::vec3 tankPos = playerTank.Root->Position;
        float rad = glm::radians(playerTank.Root->Rotation.y);
        glm::vec3 tankDir(sin(rad), 0.0f, cos(rad)); 
        
        lightingShader.setVec3("spotLight.position", tankPos + glm::vec3(0, 1.0f, 0) + tankDir * 1.5f);
        lightingShader.setVec3("spotLight.direction", tankDir);
        lightingShader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
        lightingShader.setVec3("spotLight.diffuse", 0.8f, 0.8f, 1.0f);
        lightingShader.setVec3("spotLight.specular", 1.0f, 1.0f, 1.0f);
        lightingShader.setFloat("spotLight.constant", 1.0f);
        lightingShader.setFloat("spotLight.linear", 0.09f);
        lightingShader.setFloat("spotLight.quadratic", 0.032f);
        lightingShader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
        lightingShader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(17.5f)));

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        lightingShader.setMat4("projection", projection);
        lightingShader.setMat4("view", view);

        lightingShader.setBool("isFloor", false);
        playerTank.Draw(lightingShader);
        for(auto enemy : enemies) enemy->Draw(lightingShader);
        
        lightingShader.setBool("isFloor", true);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, -0.51f, 0.0f)); 
        lightingShader.setMat4("model", model);
        lightingShader.setVec3("objectColor", 0.1f, 0.1f, 0.1f); 
        Geometry::renderPlane();
        
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        bool horizontal = true, first_iteration = true;
        unsigned int amount = 10;
        shaderBlur.use();
        for (unsigned int i = 0; i < amount; i++)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[horizontal]); 
            shaderBlur.setInt("horizontal", horizontal);
            glBindTexture(GL_TEXTURE_2D, first_iteration ? colorBuffers[1] : pingpongColorbuffers[!horizontal]);  
            
            glBindVertexArray(quadVAO);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            glBindVertexArray(0);
            
            horizontal = !horizontal;
            if (first_iteration) first_iteration = false;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        shaderBloomFinal.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, colorBuffers[0]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, pingpongColorbuffers[!horizontal]);
        
        glBindVertexArray(quadVAO);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    for(auto enemy : enemies) delete enemy;

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
    g_Resized = true;
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}
