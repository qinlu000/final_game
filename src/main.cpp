#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <cstdio>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Shader.h"
#include "Camera.h"
#include "Geometry.h"
#include "World.h"

#include <iostream>
#include <cmath>
#include <algorithm>
#include <string>
#include <vector>
#include <memory>

#include "stb_image.h"

struct SatelliteControlState;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
void processObserverCamera(GLFWwindow* window, float deltaTime);
void UpdateSatelliteControl(GLFWwindow* window, GameObject* satellite, SatelliteControlState& state, const glm::vec3& center, float deltaTime, bool controlSatellite);
void ApplySatelliteTransform(GameObject* satellite, const SatelliteControlState& state);
void InitBloomFBOs(int width, int height);
void InitShadowMap(unsigned int& fbo, unsigned int& depthMap, int size);
void RenderSceneDepth(Shader& depthShader, World& world, const std::vector<std::unique_ptr<GameObject>>& props);
void RenderMenuUI(Shader& shader, int selection, float time);
void RenderMenuText(Shader& shader, unsigned int vao, unsigned int vbo, int selection, const glm::mat4& view, const glm::mat4& projection);
void ProcessDebugPanelInput(GLFWwindow* window);
void RenderDebugPanel(Shader& shader, unsigned int vao, unsigned int vbo, float deltaTime);
void DrawRect(Shader& shader, unsigned int vao, unsigned int vbo, float x0, float y0, float x1, float y1, const glm::vec3& color, float alpha);
float MeasureTextWidth(const char* text, float scale);
void BuildTextVertices(std::vector<float>& verts, float x, float y, float scale, const char* text);
glm::vec2 ProjectToScreen(const glm::vec3& worldPos, const glm::mat4& view, const glm::mat4& projection);
unsigned int CreateCheckerTexture();
unsigned int CreateStripeTexture();
unsigned int LoadTexture2D(const std::string& path);
void ToggleMeteorShower();
void ResetMenuCamera();
void ResetGameState(World& world, SatelliteControlState& satelliteControl, GameObject* satelliteRoot);
void EnterObserveMode(World& world, SatelliteControlState& satelliteControl, GameObject* satelliteRoot);
void UpdateGameplayCamera(const Tank& player, GameObject* satelliteRoot, float deltaTime);

// settings
unsigned int SCR_WIDTH = 1200;
unsigned int SCR_HEIGHT = 800;
bool g_Resized = false;
bool g_RestartRequested = false;
bool g_ObserveRequested = false;
int g_TimeMode = 0;
float g_TimeScale = 1.0f;
bool g_TimeTogglePrev = false;
float g_ObserveSpeed = 14.0f;
glm::vec3 g_ObserveVelocity(0.0f);
bool g_ObserveResetPrev = false;
const float OBSERVE_SPEED_MIN = 2.0f;
const float OBSERVE_SPEED_MAX = 80.0f;

// --- Game State ---
enum GameState { MENU, GAME, OBSERVE };
GameState state = MENU;
int g_MenuSelection = 0;
bool g_MenuUpPrev = false;
bool g_MenuDownPrev = false;
bool g_MenuEnterPrev = false;
bool g_MenuBackPrev = false;

enum ControlTarget { CONTROL_TANK, CONTROL_SATELLITE };
ControlTarget g_ControlTarget = CONTROL_TANK;
bool g_ControlTogglePrev = false;

struct DebugPanelState {
    bool Visible = false;
    int Selection = 0;

    bool Bloom = true;
    bool Sky = true;
    bool DirShadow = true;
    bool SpotShadow = true;
    bool Constellations = true;
    bool Meteors = true;
    bool MeteorShower = false;
    bool Rocks = true;
    bool Dither = true;

    float Exposure = 1.0f;
    float MeteorShowerStartTime = 0.0f;

    bool TogglePrev = false;
    bool ShowerPrev = false;
    bool EscPrev = false;
    bool UpPrev = false;
    bool DownPrev = false;
    bool LeftPrev = false;
    bool RightPrev = false;
    bool EnterPrev = false;
    bool ResetPrev = false;
};

DebugPanelState g_DebugPanel;
constexpr int DEBUG_PANEL_OPTION_COUNT = 10;
constexpr float EXPOSURE_MIN = 0.35f;
constexpr float EXPOSURE_MAX = 2.5f;
constexpr float EXPOSURE_STEP = 0.1f;

struct SatelliteControlState {
    glm::vec3 Center = glm::vec3(0.0f);
    glm::vec3 BaseScale = glm::vec3(0.85f);
    float OrbitAngle = glm::radians(35.0f);
    float OrbitRadius = 9.0f;
    float OrbitHeight = 4.5f;
    float Yaw = 0.0f;
    float Scale = 1.0f;
};

// camera
Camera camera(glm::vec3(0.0f, 5.0f, 10.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;
float g_EffectTime = 0.0f;

// Global FBOs for resizing
unsigned int hdrFBO = 0;
unsigned int colorBuffers[2] = {0, 0};
unsigned int rboDepth = 0;
unsigned int pingpongFBO[2] = {0, 0};
unsigned int pingpongColorbuffers[2] = {0, 0};
unsigned int dirShadowFBO = 0;
unsigned int dirShadowMap = 0;
unsigned int spotShadowFBO = 0;
unsigned int spotShadowMap = 0;
unsigned int uiVAO = 0;
unsigned int uiVBO = 0;

const int DIR_SHADOW_SIZE = 2048;
const int SPOT_SHADOW_SIZE = 1024;
const float DIR_SHADOW_EXTENT = 28.0f;
const float DIR_SHADOW_NEAR = 1.0f;
const float DIR_SHADOW_FAR = 70.0f;
const float SPOT_SHADOW_NEAR = 0.6f;
const float SPOT_SHADOW_FAR = 50.0f;
const float SPOT_SHADOW_FOV = 32.0f;
const float GAME_CAM_DISTANCE = 12.5f;
const float GAME_CAM_HEIGHT = 7.0f;
const float GAME_CAM_PITCH = -23.0f;
const float SATELLITE_CAM_DISTANCE = 7.0f;
const float SATELLITE_CAM_HEIGHT = 3.2f;
const float SATELLITE_CAM_PITCH = -18.0f;
const float SATELLITE_LOOK_HEIGHT = 0.6f;
const float SATELLITE_ORBIT_AUTO_SPEED = 0.25f;
const float SATELLITE_ORBIT_SPEED = 1.2f;
const float SATELLITE_RADIUS_SPEED = 4.0f;
const float SATELLITE_HEIGHT_SPEED = 2.6f;
const float SATELLITE_ROT_SPEED = 75.0f;
const float SATELLITE_SCALE_SPEED = 0.8f;
const float SATELLITE_RADIUS_MIN = 4.0f;
const float SATELLITE_RADIUS_MAX = 18.0f;
const float SATELLITE_HEIGHT_MIN = 2.0f;
const float SATELLITE_HEIGHT_MAX = 10.0f;
const float SATELLITE_SCALE_MIN = 0.55f;
const float SATELLITE_SCALE_MAX = 1.8f;

int main()
{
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
    Shader depthShader("assets/shaders/shadow_depth.vs", "assets/shaders/shadow_depth.fs");
    Shader skyShader("assets/shaders/screen.vs", "assets/shaders/sky.fs");

    World world;
    float hudTimer = 0.0f;

    InitBloomFBOs(SCR_WIDTH, SCR_HEIGHT);
    InitShadowMap(dirShadowFBO, dirShadowMap, DIR_SHADOW_SIZE);
    InitShadowMap(spotShadowFBO, spotShadowMap, SPOT_SHADOW_SIZE);

    lightingShader.use();
    lightingShader.setInt("dirShadowMap", 2);
    lightingShader.setInt("spotShadowMap", 3);
    lightingShader.setInt("diffuseMap", 0);
    lightingShader.setBool("enableDirShadow", true);
    lightingShader.setBool("enableSpotShadow", true);

    Shader uiTextShader("assets/shaders/ui_text.vs", "assets/shaders/ui_text.fs");
    glGenVertexArrays(1, &uiVAO);
    glGenBuffers(1, &uiVBO);
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, uiVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glBindVertexArray(0);

    Shader shaderBlur("assets/shaders/screen.vs", "assets/shaders/blur.fs");
    Shader shaderBloomFinal("assets/shaders/screen.vs", "assets/shaders/final.fs");
    shaderBlur.use();
    shaderBlur.setInt("image", 0);
    shaderBloomFinal.use();
    shaderBloomFinal.setInt("scene", 0);
    shaderBloomFinal.setInt("bloomBlur", 1);
    shaderBloomFinal.setFloat("exposure", 1.0f);
    shaderBloomFinal.setFloat("bloomStrength", 1.0f);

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

    char uniformName[64];

    unsigned int checkerTex = CreateCheckerTexture();
    unsigned int stripeTex = CreateStripeTexture();
    unsigned int circuitTex = LoadTexture2D("assets/textures/neon_circuit.png");
    unsigned int warningTex = LoadTexture2D("assets/textures/neon_warning.png");
    unsigned int holoTex = LoadTexture2D("assets/textures/neon_holo.png");
    unsigned int platingTex = LoadTexture2D("assets/textures/neon_plating.png");
    unsigned int showcaseTex = LoadTexture2D("assets/textures/blue_metal_plate_diff_2k.jpg");
    unsigned int factoryWallTex = LoadTexture2D("assets/textures/ph_factory_wall_diff_2k.jpg");
    unsigned int shutterTex = LoadTexture2D("assets/textures/ph_painted_metal_shutter_diff_2k.jpg");
    unsigned int grateTex = LoadTexture2D("assets/textures/ph_metal_grate_rusty_diff_2k.jpg");
    unsigned int metalPlateTex = LoadTexture2D("assets/textures/ph_metal_plate_diff_2k.jpg");
    if (circuitTex == 0) circuitTex = checkerTex;
    if (warningTex == 0) warningTex = stripeTex;
    if (holoTex == 0) holoTex = circuitTex;
    if (platingTex == 0) platingTex = circuitTex;
    if (showcaseTex == 0) showcaseTex = platingTex;
    if (factoryWallTex == 0) factoryWallTex = platingTex;
    if (shutterTex == 0) shutterTex = platingTex;
    if (grateTex == 0) grateTex = platingTex;
    if (metalPlateTex == 0) metalPlateTex = platingTex;

    SatelliteControlState satelliteControl;
    GameObject* satelliteRoot = nullptr;

    std::vector<std::unique_ptr<GameObject>> sceneProps;
    {
        // Display platform (separate showcase area)
        auto stage = std::make_unique<GameObject>(GameObject::CUBE);
        stage->Position = glm::vec3(0.0f, -0.46f, -44.0f);
        stage->Scale = glm::vec3(36.0f, 0.18f, 14.0f);
        stage->Color = glm::vec3(1.0f);
        stage->EmissiveBoost = 0.06f;
        stage->SpecularStrength = 0.08f;
        stage->Shininess = 12.0f;
        stage->UseTexture = true;
        stage->TexScale = glm::vec2(8.0f, 3.0f);
        stage->Texture = showcaseTex;
        {
            GameObject* trim = new GameObject(GameObject::CUBE);
            trim->Position = glm::vec3(0.0f, 0.12f, 0.0f);
            trim->Scale = glm::vec3(1.02f, 0.25f, 1.02f);
            trim->Color = glm::vec3(1.0f);
            trim->EmissiveBoost = 0.18f;
            trim->SpecularStrength = 0.05f;
            trim->Shininess = 10.0f;
            trim->UseTexture = true;
            trim->TexScale = glm::vec2(8.0f, 3.0f);
            trim->Texture = holoTex;
            stage->AddChild(trim);
        }
        sceneProps.push_back(std::move(stage));

        // Core Prop 1: Power core (base + column + glow ring)
        auto powerCore = std::make_unique<GameObject>(GameObject::CUBE);
        powerCore->Position = glm::vec3(-16.0f, -0.245f, -42.0f);
        powerCore->Scale = glm::vec3(2.4f, 0.25f, 2.4f);
        powerCore->Color = glm::vec3(1.0f);
        powerCore->EmissiveBoost = 0.08f;
        powerCore->SpecularStrength = 0.2f;
        powerCore->Shininess = 20.0f;
        powerCore->UseTexture = true;
        powerCore->TexScale = glm::vec2(2.0f, 2.0f);
        powerCore->Texture = metalPlateTex;
        {
            GameObject* baseTrim = new GameObject(GameObject::CUBE);
            baseTrim->Position = glm::vec3(0.0f, 0.18f, 0.0f);
            baseTrim->Scale = glm::vec3(1.05f, 0.2f, 1.05f);
            baseTrim->Color = glm::vec3(1.0f);
            baseTrim->SpecularStrength = 0.25f;
            baseTrim->Shininess = 28.0f;
            baseTrim->UseTexture = true;
            baseTrim->Texture = circuitTex;
            powerCore->AddChild(baseTrim);

            GameObject* column = new GameObject(GameObject::CYLINDER);
            column->Position = glm::vec3(0.0f, 1.25f, 0.0f);
            column->Scale = glm::vec3(0.35f, 1.6f, 0.35f);
            column->Color = glm::vec3(1.0f);
            column->SpecularStrength = 0.6f;
            column->Shininess = 96.0f;
            column->UseTexture = true;
            column->TexScale = glm::vec2(1.0f, 2.0f);
            column->Texture = shutterTex;
            powerCore->AddChild(column);

            GameObject* ring = new GameObject(GameObject::CYLINDER);
            ring->Position = glm::vec3(0.0f, 0.8f, 0.0f);
            ring->Scale = glm::vec3(0.75f, 0.18f, 0.75f);
            ring->Color = glm::vec3(1.0f);
            ring->EmissiveBoost = 0.35f;
            ring->SpecularStrength = 0.1f;
            ring->Shininess = 16.0f;
            ring->UseTexture = true;
            ring->Texture = holoTex;
            powerCore->AddChild(ring);

            GameObject* core = new GameObject(GameObject::CUBE);
            core->Position = glm::vec3(0.0f, 1.9f, 0.0f);
            core->Scale = glm::vec3(0.42f, 0.42f, 0.42f);
            core->Color = glm::vec3(1.0f);
            core->EmissiveBoost = 0.45f;
            core->SpecularStrength = 0.08f;
            core->Shininess = 14.0f;
            core->UseTexture = true;
            core->Texture = holoTex;
            powerCore->AddChild(core);
        }
        sceneProps.push_back(std::move(powerCore));

        // Core Prop 2: Command console (angled screen + side panels)
        auto console = std::make_unique<GameObject>(GameObject::CUBE);
        console->Position = glm::vec3(16.0f, -0.07f, -42.0f);
        console->Rotation.y = 180.0f;
        console->Scale = glm::vec3(2.2f, 0.6f, 1.3f);
        console->Color = glm::vec3(1.0f);
        console->EmissiveBoost = 0.02f;
        console->SpecularStrength = 0.4f;
        console->Shininess = 48.0f;
        console->UseTexture = true;
        console->TexScale = glm::vec2(2.0f, 1.0f);
        console->Texture = shutterTex;
        {
            GameObject* controlDeck = new GameObject(GameObject::CUBE);
            controlDeck->Position = glm::vec3(0.0f, 0.35f, 0.2f);
            controlDeck->Scale = glm::vec3(1.7f, 0.25f, 0.55f);
            controlDeck->Color = glm::vec3(1.0f);
            controlDeck->EmissiveBoost = 0.06f;
            controlDeck->SpecularStrength = 0.25f;
            controlDeck->Shininess = 24.0f;
            controlDeck->UseTexture = true;
            controlDeck->Texture = circuitTex;
            console->AddChild(controlDeck);

            GameObject* screen = new GameObject(GameObject::CUBE);
            screen->Position = glm::vec3(0.0f, 0.9f, -0.35f);
            screen->Rotation.x = -25.0f;
            screen->Scale = glm::vec3(1.55f, 0.85f, 0.08f);
            screen->Color = glm::vec3(1.0f);
            screen->EmissiveBoost = 0.38f;
            screen->SpecularStrength = 0.12f;
            screen->Shininess = 14.0f;
            screen->UseTexture = true;
            screen->Texture = holoTex;
            console->AddChild(screen);

            GameObject* sidePanelL = new GameObject(GameObject::CUBE);
            sidePanelL->Position = glm::vec3(-1.0f, 0.45f, 0.0f);
            sidePanelL->Scale = glm::vec3(0.3f, 0.5f, 0.9f);
            sidePanelL->Color = glm::vec3(1.0f);
            sidePanelL->SpecularStrength = 0.2f;
            sidePanelL->Shininess = 20.0f;
            sidePanelL->UseTexture = true;
            sidePanelL->TexScale = glm::vec2(1.0f, 2.0f);
            sidePanelL->Texture = factoryWallTex;
            console->AddChild(sidePanelL);

            GameObject* sidePanelR = new GameObject(GameObject::CUBE);
            sidePanelR->Position = glm::vec3(1.0f, 0.45f, 0.0f);
            sidePanelR->Scale = glm::vec3(0.3f, 0.5f, 0.9f);
            sidePanelR->Color = glm::vec3(1.0f);
            sidePanelR->SpecularStrength = 0.2f;
            sidePanelR->Shininess = 20.0f;
            sidePanelR->UseTexture = true;
            sidePanelR->TexScale = glm::vec2(1.0f, 2.0f);
            sidePanelR->Texture = factoryWallTex;
            console->AddChild(sidePanelR);

            GameObject* antenna = new GameObject(GameObject::CYLINDER);
            antenna->Position = glm::vec3(0.9f, 0.95f, 0.45f);
            antenna->Scale = glm::vec3(0.08f, 0.75f, 0.08f);
            antenna->Color = glm::vec3(1.0f);
            antenna->SpecularStrength = 0.6f;
            antenna->Shininess = 96.0f;
            antenna->UseTexture = true;
            antenna->Texture = platingTex;
            console->AddChild(antenna);

            GameObject* antennaTip = new GameObject(GameObject::CUBE);
            antennaTip->Position = glm::vec3(0.0f, 0.9f, 0.0f);
            antennaTip->Scale = glm::vec3(0.18f, 0.18f, 0.18f);
            antennaTip->Color = glm::vec3(1.0f);
            antennaTip->EmissiveBoost = 0.3f;
            antennaTip->SpecularStrength = 0.08f;
            antennaTip->Shininess = 14.0f;
            antennaTip->UseTexture = true;
            antennaTip->Texture = holoTex;
            antenna->AddChild(antennaTip);
        }
        sceneProps.push_back(std::move(console));

        // Core Prop 3: Beacon gate (two pylons + bridge)
        auto gate = std::make_unique<GameObject>(GameObject::CUBE);
        gate->Position = glm::vec3(0.0f, -0.23f, -46.0f);
        gate->Rotation.y = 180.0f;
        gate->Scale = glm::vec3(5.0f, 0.28f, 2.8f);
        gate->Color = glm::vec3(1.0f);
        gate->EmissiveBoost = 0.06f;
        gate->SpecularStrength = 0.25f;
        gate->Shininess = 20.0f;
        gate->UseTexture = true;
        gate->TexScale = glm::vec2(3.0f, 1.5f);
        gate->Texture = grateTex;
        {
            GameObject* pylonL = new GameObject(GameObject::CYLINDER);
            pylonL->Position = glm::vec3(-1.8f, 1.55f, -0.4f);
            pylonL->Scale = glm::vec3(0.22f, 2.1f, 0.22f);
            pylonL->Color = glm::vec3(1.0f);
            pylonL->SpecularStrength = 0.5f;
            pylonL->Shininess = 80.0f;
            pylonL->UseTexture = true;
            pylonL->TexScale = glm::vec2(1.0f, 2.5f);
            pylonL->Texture = factoryWallTex;
            gate->AddChild(pylonL);

            GameObject* pylonR = new GameObject(GameObject::CYLINDER);
            pylonR->Position = glm::vec3(1.8f, 1.55f, 0.4f);
            pylonR->Scale = glm::vec3(0.22f, 2.1f, 0.22f);
            pylonR->Color = glm::vec3(1.0f);
            pylonR->SpecularStrength = 0.5f;
            pylonR->Shininess = 80.0f;
            pylonR->UseTexture = true;
            pylonR->TexScale = glm::vec2(1.0f, 2.5f);
            pylonR->Texture = factoryWallTex;
            gate->AddChild(pylonR);

            GameObject* bridge = new GameObject(GameObject::CUBE);
            bridge->Position = glm::vec3(0.0f, 2.3f, 0.0f);
            bridge->Scale = glm::vec3(2.6f, 0.2f, 0.7f);
            bridge->Color = glm::vec3(1.0f);
            bridge->EmissiveBoost = 0.25f;
            bridge->SpecularStrength = 0.3f;
            bridge->Shininess = 32.0f;
            bridge->UseTexture = true;
            bridge->Texture = circuitTex;
            gate->AddChild(bridge);

            GameObject* beacon = new GameObject(GameObject::CUBE);
            beacon->Position = glm::vec3(0.0f, 2.55f, 0.0f);
            beacon->Scale = glm::vec3(0.35f, 0.35f, 0.35f);
            beacon->Color = glm::vec3(1.0f);
            beacon->EmissiveBoost = 0.45f;
            beacon->SpecularStrength = 0.08f;
            beacon->Shininess = 14.0f;
            beacon->UseTexture = true;
            beacon->Texture = holoTex;
            gate->AddChild(beacon);
        }
        sceneProps.push_back(std::move(gate));

        // Core Prop 4: Orbital satellite (core + solar panels)
        auto satellite = std::make_unique<GameObject>(GameObject::EMPTY);
        satelliteRoot = satellite.get();
        {
            GameObject* core = new GameObject(GameObject::CUBE);
            core->Scale = glm::vec3(0.5f, 0.3f, 0.5f);
            core->Color = glm::vec3(1.0f);
            core->EmissiveBoost = 0.08f;
            core->SpecularStrength = 0.35f;
            core->Shininess = 36.0f;
            core->UseTexture = true;
            core->Texture = platingTex;
            satellite->AddChild(core);

            GameObject* glow = new GameObject(GameObject::CUBE);
            glow->Position = glm::vec3(0.0f, 0.2f, 0.0f);
            glow->Scale = glm::vec3(0.22f, 0.22f, 0.22f);
            glow->Color = glm::vec3(0.3f, 0.9f, 1.0f);
            glow->EmissiveBoost = 0.5f;
            glow->SpecularStrength = 0.08f;
            glow->Shininess = 14.0f;
            glow->UseTexture = true;
            glow->Texture = holoTex;
            satellite->AddChild(glow);

            GameObject* panelL = new GameObject(GameObject::CUBE);
            panelL->Position = glm::vec3(-1.05f, 0.0f, 0.0f);
            panelL->Scale = glm::vec3(1.25f, 0.08f, 0.55f);
            panelL->Color = glm::vec3(0.2f, 0.85f, 1.0f);
            panelL->EmissiveBoost = 0.18f;
            panelL->SpecularStrength = 0.2f;
            panelL->Shininess = 20.0f;
            panelL->UseTexture = true;
            panelL->Texture = holoTex;
            satellite->AddChild(panelL);

            GameObject* panelR = new GameObject(GameObject::CUBE);
            panelR->Position = glm::vec3(1.05f, 0.0f, 0.0f);
            panelR->Scale = glm::vec3(1.25f, 0.08f, 0.55f);
            panelR->Color = glm::vec3(0.2f, 0.85f, 1.0f);
            panelR->EmissiveBoost = 0.18f;
            panelR->SpecularStrength = 0.2f;
            panelR->Shininess = 20.0f;
            panelR->UseTexture = true;
            panelR->Texture = holoTex;
            satellite->AddChild(panelR);

            GameObject* antenna = new GameObject(GameObject::CUBE);
            antenna->Position = glm::vec3(0.0f, 0.45f, 0.0f);
            antenna->Scale = glm::vec3(0.08f, 0.42f, 0.08f);
            antenna->Color = glm::vec3(0.9f, 0.9f, 1.0f);
            antenna->EmissiveBoost = 0.2f;
            antenna->SpecularStrength = 0.18f;
            antenna->Shininess = 16.0f;
            antenna->UseTexture = true;
            antenna->Texture = platingTex;
            satellite->AddChild(antenna);
        }
        sceneProps.push_back(std::move(satellite));
    }

    satelliteControl.Center = world.GetPlayer().Root->Position;
    ApplySatelliteTransform(satelliteRoot, satelliteControl);

    while (!glfwWindowShouldClose(window))
    {
        if (g_Resized) {
            InitBloomFBOs(SCR_WIDTH, SCR_HEIGHT);
            g_Resized = false;
        }

        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        if (state == MENU) {
            ResetMenuCamera();
            g_EffectTime += deltaTime;
        }
        else if (state == GAME) {
            Tank& player = world.GetPlayer();
            bool toggleControl = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
            if (!g_DebugPanel.Visible && toggleControl && !g_ControlTogglePrev) {
                if (g_ControlTarget == CONTROL_TANK) {
                    g_ControlTarget = CONTROL_SATELLITE;
                    player.ApplyInvincible(0.2f);
                } else {
                    g_ControlTarget = CONTROL_TANK;
                    player.ApplyInvincible(3.0f);
                }
            }
            g_ControlTogglePrev = toggleControl;

            if (g_ControlTarget == CONTROL_SATELLITE) {
                player.ApplyInvincible(0.2f);
            }

            UpdateSatelliteControl(window, satelliteRoot, satelliteControl, player.Root->Position, deltaTime, g_ControlTarget == CONTROL_SATELLITE);
            if (player.Health > 0) {
                if (!g_DebugPanel.Visible && g_ControlTarget == CONTROL_TANK) {
                    player.ProcessKeyboard(window, deltaTime);
                }
                world.Update(deltaTime);
                g_EffectTime += deltaTime;

                UpdateGameplayCamera(player, satelliteRoot, deltaTime);
            } else {
                if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
                    g_RestartRequested = true;
                }
            }
        }
        else if (state == OBSERVE) {
            float scaledDelta = deltaTime * g_TimeScale;
            world.Update(scaledDelta);
            if (world.GetPlayer().Health < 100) {
                world.GetPlayer().Heal(100);
            }
            if (!g_DebugPanel.Visible) {
                processObserverCamera(window, deltaTime);
            }
            g_EffectTime += scaledDelta;
        }

        if (g_RestartRequested) {
            g_RestartRequested = false;
            ResetGameState(world, satelliteControl, satelliteRoot);
            state = GAME;
        }
        if (g_ObserveRequested) {
            g_ObserveRequested = false;
            EnterObserveMode(world, satelliteControl, satelliteRoot);
        }

        hudTimer += deltaTime;
        if (hudTimer > 0.25f) {
            hudTimer = 0.0f;
            char title[256];
            if (state == MENU) {
                const char* startLabel = (g_MenuSelection == 0) ? "[Start Game]" : " Start Game ";
                const char* observeLabel = (g_MenuSelection == 1) ? "[Observe Map]" : " Observe Map ";
                std::snprintf(
                    title,
                    sizeof(title),
                    "Neon Tank Arena | MENU: %s  %s  (W/S + Enter)",
                    startLabel,
                    observeLabel
                );
            } else if (state == OBSERVE) {
                const char* timeLabel = (g_TimeMode == 0) ? "Normal" : "Pause";
                std::snprintf(
                    title,
                    sizeof(title),
                    "OBSERVE MODE [%s] - Mouse look (360), WASD/Arrows move, Space/C or Q/E up/down, Shift fast, Ctrl slow, Alt fly, Wheel speed, R reset, M menu, Enter start, T time",
                    timeLabel
                );
            } else if (world.GetPlayer().Health > 0) {
                const Tank& player = world.GetPlayer();
                std::string buffs;
                if (player.SpeedBoostTimer > 0.0f) buffs += " SPD";
                if (player.ShieldTimer > 0.0f) buffs += " SHD";
                if (player.RapidFireTimer > 0.0f) buffs += " RPD";
                std::snprintf(
                    title,
                    sizeof(title),
                    "Neon Tank Arena | HP: %d | Score: %d | Wave: %d%s",
                    player.Health,
                    world.GetScore(),
                    world.GetWaveIndex(),
                    buffs.c_str()
                );
            } else {
                std::snprintf(
                    title,
                    sizeof(title),
                    "GAME OVER - Press R to Restart | Score: %d | Wave: %d",
                    world.GetScore(),
                    world.GetWaveIndex()
                );
            }
            glfwSetWindowTitle(window, title);
        }

        const Tank& player = world.GetPlayer();
        glm::vec3 tankPos = player.Root->Position;
        float rad = glm::radians(player.Root->Rotation.y);
        glm::vec3 tankDir(std::sin(rad), 0.0f, std::cos(rad));
        glm::vec3 spotPos = tankPos + glm::vec3(0, 1.0f, 0) + tankDir * 1.5f;
        glm::vec3 spotDir = tankDir;

        glm::vec3 dirLightDir = glm::normalize(glm::vec3(-0.2f, -1.0f, -0.3f));
        glm::vec3 shadowCenter = tankPos;
        glm::mat4 dirLightProjection = glm::ortho(-DIR_SHADOW_EXTENT, DIR_SHADOW_EXTENT, -DIR_SHADOW_EXTENT, DIR_SHADOW_EXTENT, DIR_SHADOW_NEAR, DIR_SHADOW_FAR);
        glm::mat4 dirLightView = glm::lookAt(shadowCenter - dirLightDir * 40.0f, shadowCenter, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 dirLightSpaceMatrix = dirLightProjection * dirLightView;

        glm::mat4 spotLightProjection = glm::perspective(glm::radians(SPOT_SHADOW_FOV), 1.0f, SPOT_SHADOW_NEAR, SPOT_SHADOW_FAR);
        glm::mat4 spotLightView = glm::lookAt(spotPos, spotPos + spotDir, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 spotLightSpaceMatrix = spotLightProjection * spotLightView;

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 invView = glm::inverse(view);
        glm::mat4 invProj = glm::inverse(projection);

        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(2.5f, 6.0f);

        depthShader.use();
        if (g_DebugPanel.DirShadow) {
            depthShader.setMat4("lightSpaceMatrix", dirLightSpaceMatrix);
            glViewport(0, 0, DIR_SHADOW_SIZE, DIR_SHADOW_SIZE);
            glBindFramebuffer(GL_FRAMEBUFFER, dirShadowFBO);
            glClear(GL_DEPTH_BUFFER_BIT);
            RenderSceneDepth(depthShader, world, sceneProps);
        }

        if (g_DebugPanel.SpotShadow) {
            depthShader.setMat4("lightSpaceMatrix", spotLightSpaceMatrix);
            glViewport(0, 0, SPOT_SHADOW_SIZE, SPOT_SHADOW_SIZE);
            glBindFramebuffer(GL_FRAMEBUFFER, spotShadowFBO);
            glClear(GL_DEPTH_BUFFER_BIT);
            RenderSceneDepth(depthShader, world, sceneProps);
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
        glCullFace(GL_BACK);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDisable(GL_CULL_FACE);

        glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        skyShader.use();
        skyShader.setFloat("time", g_EffectTime);
        skyShader.setMat4("invView", invView);
        skyShader.setMat4("invProj", invProj);
        skyShader.setFloat("uConstellationStrength", g_DebugPanel.Constellations ? 1.0f : 0.0f);
        skyShader.setFloat("uMeteorStrength", g_DebugPanel.Meteors ? 1.0f : 0.0f);
        skyShader.setFloat("uMeteorShower", g_DebugPanel.MeteorShower ? 1.0f : 0.0f);
        skyShader.setFloat("uMeteorShowerStart", g_DebugPanel.MeteorShowerStartTime);
        skyShader.setFloat("uRockStrength", g_DebugPanel.Rocks ? 1.0f : 0.0f);
        skyShader.setFloat("uDitherStrength", g_DebugPanel.Dither ? 1.0f : 0.0f);
        glBindVertexArray(quadVAO);
        if (g_DebugPanel.Sky) {
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);

        lightingShader.use();
        lightingShader.setFloat("time", g_EffectTime);
        lightingShader.setMat4("dirLightSpaceMatrix", dirLightSpaceMatrix);
        lightingShader.setMat4("spotLightSpaceMatrix", spotLightSpaceMatrix);
        lightingShader.setBool("enableDirShadow", g_DebugPanel.DirShadow);
        lightingShader.setBool("enableSpotShadow", g_DebugPanel.SpotShadow);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, dirShadowMap);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, spotShadowMap);

        lightingShader.setBool("useTexture", false);
        lightingShader.setVec3("viewPos", camera.Position);
        lightingShader.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
        lightingShader.setVec3("dirLight.ambient", 0.05f, 0.05f, 0.05f);
        lightingShader.setVec3("dirLight.diffuse", 0.2f, 0.2f, 0.2f);
        lightingShader.setVec3("dirLight.specular", 0.5f, 0.5f, 0.5f);

        int activeLights = 0;
        constexpr int maxLights = 16; // must match NR_POINT_LIGHTS in assets/shaders/lighting.fs

        auto addPointLight = [&](const glm::vec3& position, const glm::vec3& color) {
            if (activeLights >= maxLights) return;
            std::snprintf(uniformName, sizeof(uniformName), "pointLights[%d].position", activeLights);
            lightingShader.setVec3(uniformName, position);

            std::snprintf(uniformName, sizeof(uniformName), "pointLights[%d].ambient", activeLights);
            lightingShader.setVec3(uniformName, color * 0.1f);

            std::snprintf(uniformName, sizeof(uniformName), "pointLights[%d].diffuse", activeLights);
            lightingShader.setVec3(uniformName, color * 0.8f);

            std::snprintf(uniformName, sizeof(uniformName), "pointLights[%d].specular", activeLights);
            lightingShader.setVec3(uniformName, 1.0f, 1.0f, 1.0f);

            std::snprintf(uniformName, sizeof(uniformName), "pointLights[%d].constant", activeLights);
            lightingShader.setFloat(uniformName, 1.0f);

            std::snprintf(uniformName, sizeof(uniformName), "pointLights[%d].linear", activeLights);
            lightingShader.setFloat(uniformName, 0.09f);

            std::snprintf(uniformName, sizeof(uniformName), "pointLights[%d].quadratic", activeLights);
            lightingShader.setFloat(uniformName, 0.032f);

            activeLights++;
        };

        for (const auto& p : player.Projectiles) {
            if (!p->IsActive) continue;
            addPointLight(p->Object->Position, p->Object->Color);
        }

        for (const auto& enemy : world.GetEnemies()) {
            for (const auto& p : enemy->Projectiles) {
                if (!p->IsActive) continue;
                addPointLight(p->Object->Position, p->Object->Color);
            }
        }

        lightingShader.setInt("activePointLights", activeLights);

        lightingShader.setVec3("spotLight.position", spotPos);
        lightingShader.setVec3("spotLight.direction", spotDir);
        lightingShader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
        lightingShader.setVec3("spotLight.diffuse", 0.8f, 0.8f, 1.0f);
        lightingShader.setVec3("spotLight.specular", 1.0f, 1.0f, 1.0f);
        lightingShader.setFloat("spotLight.constant", 1.0f);
        lightingShader.setFloat("spotLight.linear", 0.09f);
        lightingShader.setFloat("spotLight.quadratic", 0.032f);
        lightingShader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
        lightingShader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(17.5f)));

        lightingShader.setMat4("projection", projection);
        lightingShader.setMat4("view", view);

        lightingShader.setBool("isFloor", false);
        world.GetPlayer().Draw(lightingShader);
        for (const auto& enemy : world.GetEnemies()) {
            enemy->Draw(lightingShader);
        }
        for (const auto& pickup : world.GetPickups()) {
            if (pickup.Object) pickup.Object->Draw(lightingShader);
        }
        if (state == MENU) {
            RenderMenuUI(lightingShader, g_MenuSelection, g_EffectTime);
        }

        for (const auto& prop : sceneProps) {
            if (prop) prop->Draw(lightingShader);
        }

        lightingShader.setBool("useTexture", true);
        lightingShader.setFloat("materialSpecular", 0.05f);
        lightingShader.setFloat("materialShininess", 8.0f);
        lightingShader.setVec2("texScale", 1.0f, 1.0f);
        lightingShader.setBool("isFloor", true);
        lightingShader.setFloat("emissiveBoost", 0.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, circuitTex);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, -0.51f, 0.0f));
        lightingShader.setMat4("model", model);
        lightingShader.setVec3("objectColor", 0.1f, 0.1f, 0.1f);
        Geometry::renderPlane();

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        bool horizontal = true;
        bool first_iteration = true;
        unsigned int amount = 6;
        if (g_DebugPanel.Bloom) {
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
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        shaderBloomFinal.use();
        shaderBloomFinal.setFloat("exposure", g_DebugPanel.Exposure);
        shaderBloomFinal.setFloat("bloomStrength", g_DebugPanel.Bloom ? 1.0f : 0.0f);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, colorBuffers[0]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, g_DebugPanel.Bloom ? pingpongColorbuffers[!horizontal] : colorBuffers[1]);

        glBindVertexArray(quadVAO);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);

        if (state == MENU || g_DebugPanel.Visible) {
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            if (state == MENU) {
                RenderMenuText(uiTextShader, uiVAO, uiVBO, g_MenuSelection, view, projection);
            }
            RenderDebugPanel(uiTextShader, uiVAO, uiVBO, deltaTime);
            glDisable(GL_BLEND);
            glEnable(GL_DEPTH_TEST);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void ToggleMeteorShower()
{
    if (!g_DebugPanel.Meteors) {
        g_DebugPanel.Meteors = true;
    }
    g_DebugPanel.MeteorShower = !g_DebugPanel.MeteorShower;
    if (g_DebugPanel.MeteorShower) {
        g_DebugPanel.MeteorShowerStartTime = g_EffectTime;
    }
}

void ResetMenuCamera()
{
    camera.Position = glm::vec3(0.0f, 4.2f, 12.5f);
    camera.Pitch = -12.0f;
    camera.Yaw = -90.0f;
    camera.SyncVectors();
    firstMouse = true;
}

void ResetGameState(World& world, SatelliteControlState& satelliteControl, GameObject* satelliteRoot)
{
    world.Reset();
    g_ControlTarget = CONTROL_TANK;
    g_ControlTogglePrev = false;

    satelliteControl = SatelliteControlState();
    satelliteControl.Center = world.GetPlayer().Root->Position;
    ApplySatelliteTransform(satelliteRoot, satelliteControl);

    const Tank& player = world.GetPlayer();
    camera.AngleAroundPlayer = 0.0f;
    camera.DistanceFromPlayer = GAME_CAM_DISTANCE;
    camera.HeightFromPlayer = GAME_CAM_HEIGHT;
    camera.Pitch = GAME_CAM_PITCH;
    camera.UpdateTPS(player.Root->Position, player.Root->Rotation.y);

    float rad = glm::radians(player.Root->Rotation.y);
    glm::vec3 forward(-std::sin(rad), 0.0f, -std::cos(rad));
    glm::vec3 lookTarget = player.Root->Position + forward * 4.0f + glm::vec3(0.0f, 2.0f, 0.0f);
    camera.Front = glm::normalize(lookTarget - camera.Position);
    camera.Right = glm::normalize(glm::cross(camera.Front, camera.WorldUp));
    camera.Up = glm::normalize(glm::cross(camera.Right, camera.Front));

    firstMouse = true;
}

void EnterObserveMode(World& world, SatelliteControlState& satelliteControl, GameObject* satelliteRoot)
{
    world.Reset();
    g_ControlTarget = CONTROL_TANK;
    g_ControlTogglePrev = false;

    satelliteControl = SatelliteControlState();
    satelliteControl.Center = world.GetPlayer().Root->Position;
    ApplySatelliteTransform(satelliteRoot, satelliteControl);

    g_TimeMode = 0;
    g_TimeScale = 1.0f;
    g_TimeTogglePrev = false;
    g_ObserveVelocity = glm::vec3(0.0f);
    g_ObserveSpeed = 14.0f;
    g_ObserveResetPrev = false;

    camera.Position = glm::vec3(0.0f, 16.0f, 24.0f);
    camera.Pitch = -25.0f;
    camera.Yaw = -90.0f;
    camera.SyncVectors();
    firstMouse = true;
}

void UpdateGameplayCamera(const Tank& player, GameObject* satelliteRoot, float deltaTime)
{
    bool useSatellite = (g_ControlTarget == CONTROL_SATELLITE) && satelliteRoot;
    glm::vec3 targetPos = useSatellite ? satelliteRoot->Position : player.Root->Position;
    float targetYaw = useSatellite ? satelliteRoot->Rotation.y : player.Root->Rotation.y;

    camera.AngleAroundPlayer = 0.0f;
    camera.DistanceFromPlayer = useSatellite ? SATELLITE_CAM_DISTANCE : GAME_CAM_DISTANCE;
    camera.HeightFromPlayer = useSatellite ? SATELLITE_CAM_HEIGHT : GAME_CAM_HEIGHT;
    camera.Pitch = useSatellite ? SATELLITE_CAM_PITCH : GAME_CAM_PITCH;

    glm::vec3 startPos = camera.Position;
    glm::vec3 startFront = camera.Front;

    camera.UpdateTPS(targetPos, targetYaw);
    glm::vec3 desiredPos = camera.Position;
    glm::vec3 desiredFront;
    if (useSatellite) {
        glm::vec3 lookTarget = targetPos + glm::vec3(0.0f, SATELLITE_LOOK_HEIGHT, 0.0f);
        desiredFront = glm::normalize(lookTarget - desiredPos);
    } else {
        float rad = glm::radians(player.Root->Rotation.y);
        glm::vec3 forward(-std::sin(rad), 0.0f, -std::cos(rad));
        glm::vec3 lookTarget = targetPos + forward * 4.0f + glm::vec3(0.0f, 2.0f, 0.0f);
        desiredFront = glm::normalize(lookTarget - desiredPos);
    }

    float smooth = useSatellite ? 10.0f : 8.0f;
    float blend = 1.0f - std::exp(-smooth * deltaTime);
    blend = std::clamp(blend, 0.0f, 1.0f);

    camera.Position = glm::mix(startPos, desiredPos, blend);
    camera.Front = glm::normalize(glm::mix(startFront, desiredFront, blend));
    camera.Right = glm::normalize(glm::cross(camera.Front, camera.WorldUp));
    camera.Up = glm::normalize(glm::cross(camera.Right, camera.Front));
}

void ProcessDebugPanelInput(GLFWwindow* window)
{
    bool togglePanel = glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS;
    if (togglePanel && !g_DebugPanel.TogglePrev) {
        g_DebugPanel.Visible = !g_DebugPanel.Visible;
        firstMouse = true;
        g_DebugPanel.UpPrev = false;
        g_DebugPanel.DownPrev = false;
        g_DebugPanel.LeftPrev = false;
        g_DebugPanel.RightPrev = false;
        g_DebugPanel.EnterPrev = false;
        g_DebugPanel.ResetPrev = false;
        g_DebugPanel.ShowerPrev = false;
    }
    g_DebugPanel.TogglePrev = togglePanel;

    bool toggleShower = glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS;
    if (toggleShower && !g_DebugPanel.ShowerPrev) {
        ToggleMeteorShower();
    }
    g_DebugPanel.ShowerPrev = toggleShower;

    bool esc = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    if (esc && !g_DebugPanel.EscPrev) {
        if (g_DebugPanel.Visible) {
            g_DebugPanel.Visible = false;
            firstMouse = true;
        } else {
            glfwSetWindowShouldClose(window, true);
        }
    }
    g_DebugPanel.EscPrev = esc;

    if (!g_DebugPanel.Visible) return;

    g_DebugPanel.Selection = std::clamp(g_DebugPanel.Selection, 0, DEBUG_PANEL_OPTION_COUNT - 1);

    bool up = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
    bool down = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
    bool left = glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    bool right = glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    bool enter = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    bool reset = glfwGetKey(window, GLFW_KEY_BACKSPACE) == GLFW_PRESS;

    if (up && !g_DebugPanel.UpPrev) {
        g_DebugPanel.Selection = (g_DebugPanel.Selection + DEBUG_PANEL_OPTION_COUNT - 1) % DEBUG_PANEL_OPTION_COUNT;
    }
    if (down && !g_DebugPanel.DownPrev) {
        g_DebugPanel.Selection = (g_DebugPanel.Selection + 1) % DEBUG_PANEL_OPTION_COUNT;
    }

    auto toggleSelectedBool = [&]() {
        switch (g_DebugPanel.Selection) {
            case 0: g_DebugPanel.Bloom = !g_DebugPanel.Bloom; break;
            case 1: g_DebugPanel.DirShadow = !g_DebugPanel.DirShadow; break;
            case 2: g_DebugPanel.SpotShadow = !g_DebugPanel.SpotShadow; break;
            case 3: g_DebugPanel.Sky = !g_DebugPanel.Sky; break;
            case 4: g_DebugPanel.Constellations = !g_DebugPanel.Constellations; break;
            case 5:
                g_DebugPanel.Meteors = !g_DebugPanel.Meteors;
                if (!g_DebugPanel.Meteors) {
                    g_DebugPanel.MeteorShower = false;
                }
                break;
            case 6:
                ToggleMeteorShower();
                break;
            case 7: g_DebugPanel.Rocks = !g_DebugPanel.Rocks; break;
            case 8: g_DebugPanel.Dither = !g_DebugPanel.Dither; break;
            default: break;
        }
    };

    if ((enter && !g_DebugPanel.EnterPrev) || (left && !g_DebugPanel.LeftPrev) || (right && !g_DebugPanel.RightPrev)) {
        if (g_DebugPanel.Selection == 9) {
            if (left && !g_DebugPanel.LeftPrev) {
                g_DebugPanel.Exposure = std::clamp(g_DebugPanel.Exposure - EXPOSURE_STEP, EXPOSURE_MIN, EXPOSURE_MAX);
            }
            if (right && !g_DebugPanel.RightPrev) {
                g_DebugPanel.Exposure = std::clamp(g_DebugPanel.Exposure + EXPOSURE_STEP, EXPOSURE_MIN, EXPOSURE_MAX);
            }
            if (enter && !g_DebugPanel.EnterPrev) {
                g_DebugPanel.Exposure = 1.0f;
            }
        } else {
            toggleSelectedBool();
        }
    }

    if (reset && !g_DebugPanel.ResetPrev) {
        g_DebugPanel.Bloom = true;
        g_DebugPanel.Sky = true;
        g_DebugPanel.DirShadow = true;
        g_DebugPanel.SpotShadow = true;
        g_DebugPanel.Constellations = true;
        g_DebugPanel.Meteors = true;
        g_DebugPanel.MeteorShower = false;
        g_DebugPanel.Rocks = true;
        g_DebugPanel.Dither = true;
        g_DebugPanel.Exposure = 1.0f;
        g_DebugPanel.MeteorShowerStartTime = g_EffectTime;
    }

    g_DebugPanel.UpPrev = up;
    g_DebugPanel.DownPrev = down;
    g_DebugPanel.LeftPrev = left;
    g_DebugPanel.RightPrev = right;
    g_DebugPanel.EnterPrev = enter;
    g_DebugPanel.ResetPrev = reset;
}

void processInput(GLFWwindow* window)
{
    ProcessDebugPanelInput(window);

    if (g_DebugPanel.Visible) {
        g_MenuUpPrev = false;
        g_MenuDownPrev = false;
        g_MenuEnterPrev = false;
        g_MenuBackPrev = false;
        g_TimeTogglePrev = false;
    } else {
        if (state == MENU) {
            bool up = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
            bool down = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
            bool enter = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
            bool startKey = glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS;
            bool observeKey = glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS;

            if ((up && !g_MenuUpPrev) || (down && !g_MenuDownPrev)) {
                g_MenuSelection = (g_MenuSelection + 1) % 2;
            }

            if ((enter && !g_MenuEnterPrev) || startKey || observeKey) {
                if (startKey) g_MenuSelection = 0;
                if (observeKey) g_MenuSelection = 1;
                if (g_MenuSelection == 0) {
                    state = GAME;
                    g_RestartRequested = true;
                } else {
                    g_ObserveRequested = true;
                    state = OBSERVE;
                }
            }

            g_MenuUpPrev = up;
            g_MenuDownPrev = down;
            g_MenuEnterPrev = enter;
            g_MenuBackPrev = false;
            g_TimeTogglePrev = false;
        } else if (state == OBSERVE) {
            bool back = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
            bool enter = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
            bool toggleTime = glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS;

            if (back && !g_MenuBackPrev) {
                state = MENU;
                firstMouse = true;
            }
            if (enter && !g_MenuEnterPrev) {
                g_RestartRequested = true;
                state = GAME;
            }
            if (toggleTime && !g_TimeTogglePrev) {
                g_TimeMode = (g_TimeMode + 1) % 2;
                g_TimeScale = (g_TimeMode == 0) ? 1.0f : 0.0f;
            }

            g_MenuBackPrev = back;
            g_MenuEnterPrev = enter;
            g_TimeTogglePrev = toggleTime;
            g_MenuUpPrev = false;
            g_MenuDownPrev = false;
        } else {
            g_MenuUpPrev = false;
            g_MenuDownPrev = false;
            g_MenuBackPrev = false;
            g_MenuEnterPrev = false;
            g_TimeTogglePrev = false;
        }
    }

    if (g_DebugPanel.Visible) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    } else if (state == GAME || state == OBSERVE) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    } else {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
}

void ApplySatelliteTransform(GameObject* satellite, const SatelliteControlState& state)
{
    if (!satellite) return;

    float x = std::cos(state.OrbitAngle) * state.OrbitRadius;
    float z = std::sin(state.OrbitAngle) * state.OrbitRadius;
    satellite->Position = state.Center + glm::vec3(x, state.OrbitHeight, z);
    satellite->Rotation = glm::vec3(0.0f, state.Yaw, 0.0f);
    satellite->Scale = state.BaseScale * state.Scale;
}

void UpdateSatelliteControl(GLFWwindow* window, GameObject* satellite, SatelliteControlState& state, const glm::vec3& center, float deltaTime, bool controlSatellite)
{
    if (!satellite) return;

    state.Center = center;

    if (!controlSatellite) {
        state.OrbitAngle += SATELLITE_ORBIT_AUTO_SPEED * deltaTime;
    }

    if (controlSatellite && !g_DebugPanel.Visible) {
        float orbitStep = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) orbitStep += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) orbitStep -= 1.0f;
        state.OrbitAngle += orbitStep * SATELLITE_ORBIT_SPEED * deltaTime;

        float radiusStep = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) radiusStep -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) radiusStep += 1.0f;
        state.OrbitRadius = std::clamp(state.OrbitRadius + radiusStep * SATELLITE_RADIUS_SPEED * deltaTime, SATELLITE_RADIUS_MIN, SATELLITE_RADIUS_MAX);

        float heightStep = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) heightStep += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) heightStep -= 1.0f;
        state.OrbitHeight = std::clamp(state.OrbitHeight + heightStep * SATELLITE_HEIGHT_SPEED * deltaTime, SATELLITE_HEIGHT_MIN, SATELLITE_HEIGHT_MAX);

        float yawStep = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS) yawStep += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS) yawStep -= 1.0f;
        state.Yaw += yawStep * SATELLITE_ROT_SPEED * deltaTime;

        float scaleStep = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) scaleStep -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) scaleStep += 1.0f;
        state.Scale = std::clamp(state.Scale + scaleStep * SATELLITE_SCALE_SPEED * deltaTime, SATELLITE_SCALE_MIN, SATELLITE_SCALE_MAX);
    }

    const float twoPi = 6.2831853f;
    if (state.OrbitAngle > twoPi) state.OrbitAngle -= twoPi;
    if (state.OrbitAngle < 0.0f) state.OrbitAngle += twoPi;

    ApplySatelliteTransform(satellite, state);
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
    if (g_DebugPanel.Visible) {
        firstMouse = true;
        return;
    }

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

    if (state == OBSERVE) {
        float yawOffset = xoffset * camera.MouseSensitivity;
        float pitchOffset = yoffset * camera.MouseSensitivity;
        camera.Yaw += yawOffset;
        camera.Pitch += pitchOffset;
        camera.SyncVectors();
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    if (state == OBSERVE) {
        g_ObserveSpeed = std::clamp(g_ObserveSpeed + static_cast<float>(yoffset) * 2.5f, OBSERVE_SPEED_MIN, OBSERVE_SPEED_MAX);
        return;
    }
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

void processObserverCamera(GLFWwindow* window, float deltaTime)
{
    bool fast = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    bool slow = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;
    bool fly = glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS;

    glm::vec3 forward = camera.Front;
    if (!fly) {
        forward.y = 0.0f;
        float len = glm::length(forward);
        if (len < 0.001f) forward = glm::vec3(0.0f, 0.0f, -1.0f);
        else forward /= len;
    }
    glm::vec3 right = glm::normalize(glm::cross(forward, camera.WorldUp));
    if (glm::length(right) < 0.001f) right = camera.Right;

    glm::vec3 moveDir(0.0f);
    bool moveForward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
    bool moveBackward = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
    bool moveLeft = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    bool moveRight = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    if (moveForward) moveDir += forward;
    if (moveBackward) moveDir -= forward;
    if (moveLeft) moveDir -= right;
    if (moveRight) moveDir += right;

    bool moveUp = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    bool moveDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;
    if (moveUp) moveDir += camera.WorldUp;
    if (moveDown) moveDir -= camera.WorldUp;

    float speed = g_ObserveSpeed;
    if (fast) speed *= 3.0f;
    if (slow) speed *= 0.35f;

    glm::vec3 desired(0.0f);
    if (glm::length(moveDir) > 0.001f) {
        desired = glm::normalize(moveDir) * speed;
    }

    float accel = 10.0f;
    float blend = 1.0f - std::exp(-accel * deltaTime);
    g_ObserveVelocity = glm::mix(g_ObserveVelocity, desired, blend);
    camera.Position += g_ObserveVelocity * deltaTime;

    bool reset = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    if (reset && !g_ObserveResetPrev) {
        camera.Position = glm::vec3(0.0f, 16.0f, 24.0f);
        camera.Pitch = -25.0f;
        camera.Yaw = -90.0f;
        camera.SyncVectors();
        g_ObserveVelocity = glm::vec3(0.0f);
        firstMouse = true;
    }
    g_ObserveResetPrev = reset;
}

void InitBloomFBOs(int width, int height) {
    if (hdrFBO != 0) {
        glDeleteFramebuffers(1, &hdrFBO);
        glDeleteTextures(2, colorBuffers);
        glDeleteRenderbuffers(1, &rboDepth);
        glDeleteFramebuffers(2, pingpongFBO);
        glDeleteTextures(2, pingpongColorbuffers);
    }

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

void InitShadowMap(unsigned int& fbo, unsigned int& depthMap, int size) {
    glGenFramebuffers(1, &fbo);
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void RenderSceneDepth(Shader& depthShader, World& world, const std::vector<std::unique_ptr<GameObject>>& props) {
    world.GetPlayer().Draw(depthShader);
    for (const auto& enemy : world.GetEnemies()) {
        enemy->Draw(depthShader);
    }
    for (const auto& pickup : world.GetPickups()) {
        if (pickup.Object) pickup.Object->Draw(depthShader);
    }
    for (const auto& prop : props) {
        if (prop) prop->Draw(depthShader);
    }

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, -0.51f, 0.0f));
    depthShader.setMat4("model", model);
    Geometry::renderPlane();
}

void RenderMenuUI(Shader& shader, int selection, float time) {
    float pulse = 0.5f + 0.5f * std::sin(time * 2.0f);
    float highlight = 0.35f + pulse * 0.35f;

    static GameObject startPanel(GameObject::CUBE);
    static GameObject observePanel(GameObject::CUBE);
    static GameObject selector(GameObject::CUBE);
    static bool initialized = false;
    if (!initialized) {
        startPanel.Position = glm::vec3(0.0f, 2.4f, 4.0f);
        startPanel.Scale = glm::vec3(7.0f, 1.1f, 0.3f);
        startPanel.Color = glm::vec3(0.1f, 0.9f, 0.4f);

        observePanel.Position = glm::vec3(0.0f, 0.9f, 4.0f);
        observePanel.Scale = glm::vec3(7.0f, 1.1f, 0.3f);
        observePanel.Color = glm::vec3(0.2f, 0.6f, 1.0f);

        selector.Position = glm::vec3(-4.2f, 2.4f, 4.0f);
        selector.Scale = glm::vec3(0.5f, 0.5f, 0.5f);
        selector.Color = glm::vec3(1.0f, 1.0f, 0.2f);

        initialized = true;
    }

    startPanel.EmissiveBoost = (selection == 0) ? highlight : 0.1f;
    observePanel.EmissiveBoost = (selection == 1) ? highlight : 0.1f;
    selector.Position.y = (selection == 0) ? 2.4f : 0.9f;
    selector.EmissiveBoost = 0.6f + 0.3f * pulse;

    startPanel.Draw(shader);
    observePanel.Draw(shader);
    selector.Draw(shader);
}

struct Glyph {
    char c;
    uint8_t rows[7];
};

const uint8_t* GetGlyphRows(char c) {
    static const Glyph glyphs[] = {
        {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
        {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
        {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
        {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
        {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
        {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
        {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E}},
        {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
        {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
        {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
        {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
        {'M', {0x11, 0x1B, 0x15, 0x11, 0x11, 0x11, 0x11}},
        {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
        {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
        {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
        {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
        {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
        {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
        {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
        {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
        {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
        {'X', {0x11, 0x0A, 0x04, 0x04, 0x04, 0x0A, 0x11}},
        {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
        {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
        {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
        {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
        {'3', {0x0E, 0x11, 0x01, 0x06, 0x01, 0x11, 0x0E}},
        {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
        {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
        {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
        {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
        {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
        {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
        {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
        {':', {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}},
        {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}
    };

    if (c >= 'a' && c <= 'z') {
        c = static_cast<char>(c - 'a' + 'A');
    }

    for (const auto& glyph : glyphs) {
        if (glyph.c == c) {
            return glyph.rows;
        }
    }
    return nullptr;
}

float MeasureTextWidth(const char* text, float scale) {
    const int charWidth = 6;
    int count = 0;
    for (const char* p = text; *p; ++p) {
        count++;
    }
    if (count == 0) return 0.0f;
    return (count * charWidth - 1) * scale;
}

void AppendQuad(std::vector<float>& verts, float x0, float y0, float x1, float y1) {
    verts.push_back(x0); verts.push_back(y0);
    verts.push_back(x1); verts.push_back(y0);
    verts.push_back(x1); verts.push_back(y1);

    verts.push_back(x0); verts.push_back(y0);
    verts.push_back(x1); verts.push_back(y1);
    verts.push_back(x0); verts.push_back(y1);
}

void BuildTextVertices(std::vector<float>& verts, float x, float y, float scale, const char* text) {
    const int glyphW = 5;
    const int glyphH = 7;
    const int spacing = 1;

    float cursorX = x;
    for (const char* p = text; *p; ++p) {
        const uint8_t* rows = GetGlyphRows(*p);
        if (!rows) {
            cursorX += (glyphW + spacing) * scale;
            continue;
        }

        for (int row = 0; row < glyphH; ++row) {
            uint8_t bits = rows[row];
            for (int col = 0; col < glyphW; ++col) {
                if (bits & (1 << (glyphW - 1 - col))) {
                    float x0 = cursorX + col * scale;
                    float y0 = y + row * scale;
                    float x1 = x0 + scale;
                    float y1 = y0 + scale;
                    AppendQuad(verts, x0, y0, x1, y1);
                }
            }
        }

        cursorX += (glyphW + spacing) * scale;
    }
}

void DrawText(Shader& shader, unsigned int vao, unsigned int vbo, const char* text, float x, float y, float scale, const glm::vec3& color, float alpha) {
    std::vector<float> verts;
    BuildTextVertices(verts, x, y, scale, text);
    if (verts.empty()) return;

    shader.use();
    shader.setVec2("uResolution", glm::vec2(static_cast<float>(SCR_WIDTH), static_cast<float>(SCR_HEIGHT)));
    shader.setVec3("uColor", color);
    shader.setFloat("uAlpha", alpha);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size() / 2));
    glBindVertexArray(0);
}

void DrawRect(Shader& shader, unsigned int vao, unsigned int vbo, float x0, float y0, float x1, float y1, const glm::vec3& color, float alpha) {
    std::vector<float> verts;
    AppendQuad(verts, x0, y0, x1, y1);

    shader.use();
    shader.setVec2("uResolution", glm::vec2(static_cast<float>(SCR_WIDTH), static_cast<float>(SCR_HEIGHT)));
    shader.setVec3("uColor", color);
    shader.setFloat("uAlpha", alpha);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size() / 2));
    glBindVertexArray(0);
}

void RenderDebugPanel(Shader& shader, unsigned int vao, unsigned int vbo, float frameDeltaTime) {
    if (!g_DebugPanel.Visible) return;

    const float scale = 4.0f;
    const float x = 24.0f;
    const float y = 24.0f;
    const float pad = 14.0f;
    const float lineHeight = (7.0f + 2.0f) * scale;

    const char* header = "GRAPHICS PANEL";

    auto boolText = [](bool value) { return value ? "ON" : "OFF"; };

    std::vector<std::string> lines;
    lines.reserve(DEBUG_PANEL_OPTION_COUNT);
    lines.push_back(std::string("BLOOM: ") + boolText(g_DebugPanel.Bloom));
    lines.push_back(std::string("DIR SHADOW: ") + boolText(g_DebugPanel.DirShadow));
    lines.push_back(std::string("SPOT SHADOW: ") + boolText(g_DebugPanel.SpotShadow));
    lines.push_back(std::string("SKY: ") + boolText(g_DebugPanel.Sky));
    lines.push_back(std::string("CONSTELL: ") + boolText(g_DebugPanel.Constellations));
    lines.push_back(std::string("METEOR: ") + boolText(g_DebugPanel.Meteors));
    lines.push_back(std::string("METEOR SHOWER: ") + boolText(g_DebugPanel.MeteorShower));
    lines.push_back(std::string("ROCKS: ") + boolText(g_DebugPanel.Rocks));
    lines.push_back(std::string("DITHER: ") + boolText(g_DebugPanel.Dither));
    {
        char exposureLine[64];
        std::snprintf(exposureLine, sizeof(exposureLine), "EXPOSURE: %.1f", g_DebugPanel.Exposure);
        lines.push_back(exposureLine);
    }

    const char* help[] = {
        "UP DOWN SELECT",
        "ENTER TOGGLE",
        "LEFT RIGHT CHANGE",
        "F1 CLOSE  F2 SHOWER",
        "BACKSPACE RESET"
    };
    const int helpCount = static_cast<int>(sizeof(help) / sizeof(help[0]));

    float maxWidth = MeasureTextWidth(header, scale);
    for (const auto& line : lines) {
        maxWidth = std::max(maxWidth, MeasureTextWidth(line.c_str(), scale));
    }
    for (int i = 0; i < helpCount; ++i) {
        maxWidth = std::max(maxWidth, MeasureTextWidth(help[i], scale));
    }

    char fpsLine[32];
    float fps = (frameDeltaTime > 0.00001f) ? (1.0f / frameDeltaTime) : 0.0f;
    std::snprintf(fpsLine, sizeof(fpsLine), "FPS: %d", static_cast<int>(std::round(fps)));
    maxWidth = std::max(maxWidth, MeasureTextWidth(fpsLine, scale));

    float panelWidth = maxWidth + pad * 2.0f;
    float panelHeight = pad * 2.0f + lineHeight * (1.0f + static_cast<float>(lines.size()) + 0.5f + helpCount + 1.0f);

    glm::vec3 bgColor(0.02f, 0.03f, 0.06f);
    glm::vec3 borderColor(0.2f, 0.6f, 1.0f);
    glm::vec3 titleColor(0.85f, 0.9f, 1.0f);
    glm::vec3 highlightColor(1.0f, 0.9f, 0.3f);

    DrawRect(shader, vao, vbo, x, y, x + panelWidth, y + panelHeight, bgColor, 0.70f);
    DrawRect(shader, vao, vbo, x, y, x + panelWidth, y + 3.0f, borderColor, 0.95f);

    float cursorY = y + pad;
    DrawText(shader, vao, vbo, header, x + pad, cursorY, scale, titleColor, 0.95f);
    cursorY += lineHeight * 1.2f;

    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        float textY = cursorY + i * lineHeight;
        if (i == g_DebugPanel.Selection) {
            DrawRect(shader, vao, vbo, x + pad * 0.5f, textY - scale * 0.6f, x + panelWidth - pad * 0.5f, textY + 7.0f * scale + scale * 0.6f, highlightColor, 0.16f);
            DrawRect(shader, vao, vbo, x + pad * 0.5f, textY + scale * 1.0f, x + pad * 0.5f + scale * 0.7f, textY + scale * 6.0f, highlightColor, 0.85f);
        }
        DrawText(shader, vao, vbo, lines[i].c_str(), x + pad * 1.4f, textY, scale, (i == g_DebugPanel.Selection) ? highlightColor : titleColor, 0.92f);
    }

    cursorY += static_cast<float>(lines.size()) * lineHeight + lineHeight * 0.4f;
    for (int i = 0; i < helpCount; ++i) {
        DrawText(shader, vao, vbo, help[i], x + pad, cursorY + i * lineHeight, scale, titleColor, 0.75f);
    }

    cursorY += helpCount * lineHeight + lineHeight * 0.2f;
    DrawText(shader, vao, vbo, fpsLine, x + pad, cursorY, scale, titleColor, 0.85f);
}

glm::vec2 ProjectToScreen(const glm::vec3& worldPos, const glm::mat4& view, const glm::mat4& projection) {
    glm::vec4 clip = projection * view * glm::vec4(worldPos, 1.0f);
    if (clip.w == 0.0f) {
        return glm::vec2(-10000.0f);
    }
    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    glm::vec2 screen;
    screen.x = (ndc.x * 0.5f + 0.5f) * static_cast<float>(SCR_WIDTH);
    screen.y = (1.0f - (ndc.y * 0.5f + 0.5f)) * static_cast<float>(SCR_HEIGHT);
    return screen;
}

void RenderMenuText(Shader& shader, unsigned int vao, unsigned int vbo, int selection, const glm::mat4& view, const glm::mat4& projection) {
    const char* startText = "START GAME";
    const char* observeText = "OBSERVE MAP";

    glm::vec3 startPanelCenter(0.0f, 2.4f, 4.0f);
    glm::vec3 observePanelCenter(0.0f, 0.9f, 4.0f);
    float panelHalfWidth = 3.5f;

    glm::vec2 startCenter = ProjectToScreen(startPanelCenter, view, projection);
    glm::vec2 observeCenter = ProjectToScreen(observePanelCenter, view, projection);
    glm::vec2 startRight = ProjectToScreen(startPanelCenter + glm::vec3(panelHalfWidth, 0.0f, 0.0f), view, projection);
    glm::vec2 observeRight = ProjectToScreen(observePanelCenter + glm::vec3(panelHalfWidth, 0.0f, 0.0f), view, projection);

    float startPanelWidth = std::abs(startRight.x - startCenter.x) * 2.0f;
    float observePanelWidth = std::abs(observeRight.x - observeCenter.x) * 2.0f;

    float baseStartWidth = MeasureTextWidth(startText, 1.0f);
    float baseObserveWidth = MeasureTextWidth(observeText, 1.0f);
    float scaleStart = (startPanelWidth * 0.7f) / baseStartWidth;
    float scaleObserve = (observePanelWidth * 0.7f) / baseObserveWidth;
    float scale = std::min(scaleStart, scaleObserve);
    if (scale < 6.0f) scale = 6.0f;

    float startWidth = baseStartWidth * scale;
    float observeWidth = baseObserveWidth * scale;
    float startHeight = 7.0f * scale;
    float observeHeight = 7.0f * scale;

    float startX = startCenter.x - startWidth * 0.5f;
    float observeX = observeCenter.x - observeWidth * 0.5f;
    float startY = startCenter.y - startHeight * 0.5f;
    float observeY = observeCenter.y - observeHeight * 0.5f;

    glm::vec3 normalColor(0.85f, 0.9f, 1.0f);
    glm::vec3 highlightColor(1.0f, 0.9f, 0.3f);
    DrawText(shader, vao, vbo, startText, startX, startY, scale, selection == 0 ? highlightColor : normalColor, 0.95f);
    DrawText(shader, vao, vbo, observeText, observeX, observeY, scale, selection == 1 ? highlightColor : normalColor, 0.95f);

    float barX = (selection == 0 ? startX : observeX) - scale * 2.0f;
    float barY = (selection == 0 ? startY : observeY);
    std::vector<float> barVerts;
    AppendQuad(barVerts, barX, barY + scale * 1.0f, barX + scale * 0.8f, barY + scale * 4.0f);

    shader.use();
    shader.setVec2("uResolution", glm::vec2(static_cast<float>(SCR_WIDTH), static_cast<float>(SCR_HEIGHT)));
    shader.setVec3("uColor", glm::vec3(1.0f, 0.95f, 0.2f));
    shader.setFloat("uAlpha", 0.9f);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, barVerts.size() * sizeof(float), barVerts.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(barVerts.size() / 2));
    glBindVertexArray(0);
}

unsigned int CreateCheckerTexture() {
    const int size = 64;
    const int cell = 8;
    std::vector<unsigned char> data(size * size * 3);

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            bool odd = ((x / cell) + (y / cell)) % 2 == 1;
            unsigned char value = odd ? 220 : 40;
            size_t idx = (y * size + x) * 3;
            data[idx + 0] = value;
            data[idx + 1] = value;
            data[idx + 2] = value;
        }
    }

    unsigned int tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

unsigned int CreateStripeTexture() {
    const int size = 64;
    const int stripe = 6;
    std::vector<unsigned char> data(size * size * 3);

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            bool band = ((x + y) / stripe) % 2 == 0;
            unsigned char r = band ? 230 : 20;
            unsigned char g = band ? 180 : 20;
            unsigned char b = band ? 30 : 20;
            size_t idx = (y * size + x) * 3;
            data[idx + 0] = r;
            data[idx + 1] = g;
            data[idx + 2] = b;
        }
    }

    unsigned int tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

unsigned int LoadTexture2D(const std::string& path) {
    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
    if (!data) {
        return 0;
    }

    GLenum format = GL_RGB;
    GLenum internalFormat = GL_SRGB8;
    if (channels == 1) {
        format = GL_RED;
        internalFormat = GL_R8;
    } else if (channels == 2) {
        format = GL_RG;
        internalFormat = GL_RG8;
    } else if (channels == 4) {
        format = GL_RGBA;
        internalFormat = GL_SRGB8_ALPHA8;
    }

    unsigned int tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    return tex;
}
