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
#include <random>
#include <string>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
void InitBloomFBOs(int width, int height);
void CheckCollisions(Tank& player, std::vector<Enemy*>& enemies);

// settings
unsigned int SCR_WIDTH = 1200;
unsigned int SCR_HEIGHT = 800;
bool g_Resized = false;
bool g_RestartRequested = false;

// --- Game State ---
enum GameState { MENU, GAME };
GameState state = MENU;
float g_MouseDeltaX = 0.0f;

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

struct Pickup {
    enum Type { HEALTH, SPEED };
    GameObject* Object = nullptr;
    Type PickupType = HEALTH;
    float LifeTime = 0.0f;
};

void SpawnWave(std::vector<Enemy*>& enemies, int waveIndex, std::mt19937& rng) {
    std::uniform_real_distribution<float> angleDist(0.0f, 6.283185f);
    std::uniform_real_distribution<float> radiusDist(12.0f, 20.0f + waveIndex * 2.0f);

    int count = 3 + waveIndex * 2;
    for (int i = 0; i < count; ++i) {
        float angle = angleDist(rng);
        float radius = radiusDist(rng);
        glm::vec3 pos(radius * cos(angle), 0.0f, radius * sin(angle));
        enemies.push_back(new Enemy(pos));
    }
}

void SpawnPickup(std::vector<Pickup>& pickups, glm::vec3 pos, Pickup::Type type) {
    Pickup pickup;
    pickup.PickupType = type;
    pickup.LifeTime = 12.0f;
    pickup.Object = new GameObject(GameObject::CYLINDER);
    pickup.Object->Position = pos + glm::vec3(0.0f, 0.6f, 0.0f);
    pickup.Object->Scale = glm::vec3(0.3f, 0.2f, 0.3f);
    pickup.Object->Rotation = glm::vec3(90.0f, 0.0f, 0.0f);
    pickup.Object->EmissiveBoost = 0.8f;
    if (type == Pickup::HEALTH) {
        pickup.Object->Color = glm::vec3(0.2f, 1.0f, 0.2f);
    } else {
        pickup.Object->Color = glm::vec3(1.0f, 0.8f, 0.1f);
    }
    pickups.push_back(pickup);
}

void TrySpawnPickup(std::vector<Pickup>& pickups, glm::vec3 pos, std::mt19937& rng) {
    std::uniform_real_distribution<float> chanceDist(0.0f, 1.0f);
    if (chanceDist(rng) > 0.35f) return;

    std::uniform_int_distribution<int> typeDist(0, 1);
    Pickup::Type type = (typeDist(rng) == 0) ? Pickup::HEALTH : Pickup::SPEED;
    SpawnPickup(pickups, pos, type);
}

void UpdatePickups(std::vector<Pickup>& pickups, Tank& player, float deltaTime) {
    for (int i = 0; i < pickups.size(); ++i) {
        Pickup& pickup = pickups[i];
        if (!pickup.Object) continue;

        pickup.LifeTime -= deltaTime;
        pickup.Object->Rotation.y += 90.0f * deltaTime;
        pickup.Object->Position.y = 0.6f + sin(glfwGetTime() * 2.0f) * 0.1f;

        float dist = glm::length(pickup.Object->Position - player.Root->Position);
        if (dist < 1.5f) {
            if (pickup.PickupType == Pickup::HEALTH) {
                player.Heal(25);
            } else {
                player.ApplySpeedBoost(6.0f, 1.8f);
            }
            delete pickup.Object;
            pickups.erase(pickups.begin() + i);
            i--;
            continue;
        }

        if (pickup.LifeTime <= 0.0f) {
            delete pickup.Object;
            pickups.erase(pickups.begin() + i);
            i--;
        }
    }
}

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

void CheckCollisions(Tank& player, std::vector<Enemy*>& enemies) {
    // 1. Enemy Projectiles hitting Player
    for (auto enemy : enemies) {
        for (auto p : enemy->Projectiles) {
            if (p->IsActive) {
                float dist = glm::length(p->Object->Position - player.Root->Position);
                // Player radius approx 1.5
                if (dist < 2.0f) {
                    player.TakeDamage(10);
                    p->IsActive = false;
                    std::cout << "Player Hit! Health: " << player.Health << std::endl;
                }
            }
        }
    }

    // 2. Player Projectiles hitting Enemies
    for (auto p : player.Projectiles) {
        if (!p->IsActive) continue;
        for (auto enemy : enemies) {
            if (!enemy->IsAlive) continue;
            float dist = glm::length(p->Object->Position - enemy->Root->Position);
            // Enemy radius approx 1.5
            if (dist < 2.5f) {
                 enemy->TakeDamage(25.0f); // 4 shots to kill
                 p->IsActive = false;
            }
        }
    }
}

int main()
{
    // ... (Init) ...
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
    std::vector<Pickup> pickups;
    std::mt19937 rng(std::random_device{}());
    int score = 0;
    int waveIndex = 1;
    bool waveActive = false;
    float waveCooldown = 0.0f;
    float hudTimer = 0.0f;

    // Initialize Bloom FBOs
    InitBloomFBOs(SCR_WIDTH, SCR_HEIGHT);

    Shader shaderBlur("assets/shaders/screen.vs", "assets/shaders/blur.fs");
    Shader shaderBloomFinal("assets/shaders/screen.vs", "assets/shaders/final.fs");
    shaderBlur.use();
    shaderBlur.setInt("image", 0);
    shaderBloomFinal.use();
    shaderBloomFinal.setInt("scene", 0);
    shaderBloomFinal.setInt("bloomBlur", 1);
    shaderBloomFinal.setFloat("exposure", 1.0f); 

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

        // --- Logic Update ---
        if (state == MENU) {
            // Static Camera (Paused/Standby)
            // Just set it to a fixed nice angle
            camera.Position = glm::vec3(0.0f, 6.0f, 12.0f);
            camera.Pitch = -25.0f;
            camera.Yaw = -90.0f;
            camera.SyncVectors();
            
            // Do NOT update tank or enemies (Pause)
        }
        else if (state == GAME) {
            if (playerTank.Health > 0) {
                playerTank.ProcessKeyboard(window, deltaTime); 
                playerTank.Update(deltaTime);
                
                // Update Enemies
                for(auto enemy : enemies) {
                     enemy->Update(playerTank.Root->Position, deltaTime); 
                }
                
                // Collisions
                CheckCollisions(playerTank, enemies);

                // Drops and score
                for (auto enemy : enemies) {
                    if (!enemy->IsAlive && !enemy->HasDroppedPickup) {
                        score += 100;
                        TrySpawnPickup(pickups, enemy->Root->Position, rng);
                        enemy->HasDroppedPickup = true;
                    }
                }

                UpdatePickups(pickups, playerTank, deltaTime);

                // Cleanup dead enemies with no active projectiles
                for (int i = 0; i < enemies.size(); ++i) {
                    if (!enemies[i]->IsAlive && enemies[i]->Projectiles.empty()) {
                        delete enemies[i];
                        enemies.erase(enemies.begin() + i);
                        i--;
                    }
                }

                int aliveCount = 0;
                for (auto enemy : enemies) {
                    if (enemy->IsAlive) aliveCount++;
                }
                if (waveActive && aliveCount == 0) {
                    waveActive = false;
                    waveCooldown = 3.0f;
                    waveIndex++;
                }
                if (!waveActive) {
                    waveCooldown -= deltaTime;
                    if (waveCooldown <= 0.0f) {
                        SpawnWave(enemies, waveIndex, rng);
                        waveActive = true;
                        waveCooldown = 0.0f;
                    }
                }
                
                // Rigid Follow Camera (Simplest & Effective)
                // 1. Force Camera to stay behind tank
                camera.AngleAroundPlayer = 0.0f; 
                camera.Pitch = -15.0f;
                camera.UpdateTPS(playerTank.Root->Position, playerTank.Root->Rotation.y);
                
                // 2. Mouse Controls Turret (Not Camera)
                // Use global delta from mouse_callback
                playerTank.Turret->Rotation.y -= g_MouseDeltaX * 0.1f; // Sensitivity
                g_MouseDeltaX = 0.0f; // Reset per frame
            } else {
                if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
                    g_RestartRequested = true;
                }
            }
        }

        if (g_RestartRequested) {
            g_RestartRequested = false;
            playerTank.Reset();
            for (auto enemy : enemies) delete enemy;
            enemies.clear();
            for (auto& pickup : pickups) {
                delete pickup.Object;
            }
            pickups.clear();
            score = 0;
            waveIndex = 1;
            waveActive = false;
            waveCooldown = 0.0f;
            state = GAME;
        }

        hudTimer += deltaTime;
        if (hudTimer > 0.25f) {
            hudTimer = 0.0f;
            char title[256];
            if (state == MENU) {
                snprintf(title, sizeof(title), "Neon Tank Arena - Press ENTER to Start");
            } else if (playerTank.Health > 0) {
                snprintf(title, sizeof(title), "Neon Tank Arena | HP: %d | Score: %d | Wave: %d", playerTank.Health, score, waveIndex);
            } else {
                snprintf(title, sizeof(title), "GAME OVER - Press R to Restart | Score: %d | Wave: %d", score, waveIndex);
            }
            glfwSetWindowTitle(window, title);
        }

        glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        lightingShader.use();
        lightingShader.setFloat("time", currentFrame);
        
        lightingShader.setVec3("viewPos", camera.Position);
        lightingShader.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
        lightingShader.setVec3("dirLight.ambient", 0.05f, 0.05f, 0.05f);
        lightingShader.setVec3("dirLight.diffuse", 0.2f, 0.2f, 0.2f); 
        lightingShader.setVec3("dirLight.specular", 0.5f, 0.5f, 0.5f);

        int activeLights = 0;
        int maxLights = 6;
        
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
        for (auto& pickup : pickups) {
            if (pickup.Object) pickup.Object->Draw(lightingShader);
        }
        
        lightingShader.setBool("isFloor", true);
        lightingShader.setFloat("emissiveBoost", 0.0f);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, -0.51f, 0.0f)); 
        lightingShader.setMat4("model", model);
        lightingShader.setVec3("objectColor", 0.1f, 0.1f, 0.1f); 
        Geometry::renderPlane();
        
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        bool horizontal = true, first_iteration = true;
        unsigned int amount = 6;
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
        shaderBloomFinal.setFloat("exposure", 1.0f); // Make sure exposure is set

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

// In processInput, handle MENU transition
    if (state == MENU) {
        if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
            state = GAME;
            // Initialize TPS Camera
            camera.AngleAroundPlayer = 0.0f; // Reset Mouse Offset
            camera.Pitch = -15.0f;
            // Force an initial update to 'snap' the camera
            // (We can't call UpdateTPS here easily without Tank pos, 
            // but the first frame of Game Loop will handle it)
        }
    }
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

    if (state == MENU) {
        camera.ProcessMouseMovement(xoffset, yoffset);
    } 
    else if (state == GAME) {
        g_MouseDeltaX += xoffset;
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}
