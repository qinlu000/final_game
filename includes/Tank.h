#ifndef TANK_H
#define TANK_H

#include "GameConstants.h"
#include "GameObject.h"
#include "Projectile.h"
#include <GLFW/glfw3.h>
#include <vector>
#include <memory>
#include <algorithm>
#include <cmath>

class Tank {
public:
    GameObject* Root;   // Tank Body Root
    GameObject* Turret; // Child of Body
    GameObject* Barrel; // Child of Turret
    GameObject* Radar;  // Child of Turret (New)
    
    std::vector<std::unique_ptr<Projectile>> Projectiles;
    
    // Tank logic vars
    float speed = 5.0f;
    float rotSpeed = 45.0f; // degrees per second
    float lastShotTime = 0.0f;
    int Health = 100;
    float HitFlashTimer = 0.0f;
    float SpeedBoostTimer = 0.0f;
    float SpeedBoostMultiplier = 1.6f;
    float ShieldTimer = 0.0f;
    float ShieldDamageFactor = 0.5f;
    float InvincibleTimer = 0.0f;
    float RapidFireTimer = 0.0f;
    float ShotCooldownBase = 0.5f;
    float ShotCooldownMultiplier = 1.0f;
    float DamageMultiplier = 1.0f;

    void TakeDamage(int damage) {
        if (InvincibleTimer > 0.0f) {
            return;
        }
        int applied = damage;
        if (ShieldTimer > 0.0f) {
            applied = static_cast<int>(damage * ShieldDamageFactor);
        }
        Health -= applied;
        if (Health < 0) Health = 0;
        HitFlashTimer = 0.15f;
    }

    void Heal(int amount) {
        Health += amount;
        if (Health > 100) Health = 100;
    }

    void ApplySpeedBoost(float duration, float multiplier) {
        SpeedBoostTimer = duration;
        SpeedBoostMultiplier = multiplier;
    }

    void ApplyShield(float duration, float damageFactor) {
        ShieldTimer = duration;
        ShieldDamageFactor = damageFactor;
    }

    void ApplyInvincible(float duration) {
        if (duration > InvincibleTimer) {
            InvincibleTimer = duration;
        }
    }

    void ApplyRapidFire(float duration, float cooldownMultiplier, float damageMultiplier) {
        RapidFireTimer = duration;
        ShotCooldownMultiplier = cooldownMultiplier;
        DamageMultiplier = damageMultiplier;
    }

    Tank() {
        // --- 1. Root Node (Logic Only) ---
        // This invisible node handles Movement/Rotation without distorting children 
        Root = new GameObject(GameObject::EMPTY); // No drawing, just transform
        Root->Scale = glm::vec3(1.0f, 1.0f, 1.0f); // Uniform scale to prevent distortion

        // --- 2. Main Hull (Visual Body) ---
        GameObject* body = new GameObject(GameObject::CUBE);
        body->Scale = glm::vec3(1.2f, 0.6f, 1.8f); // Hull Shape
        body->Color = glm::vec3(0.05f, 0.05f, 0.08f); // Dark Grey
        body->Position = glm::vec3(0.0f, 0.3f, 0.0f); // Lifted off ground
        Root->AddChild(body);

        // --- 3. Treads (Left & Right) ---
        // Helper to create a complex tread loop
        auto CreateTread = [&](glm::vec3 pos) -> GameObject* {
            GameObject* treadGroup = new GameObject(GameObject::EMPTY);
            treadGroup->Position = pos;
            treadGroup->Scale = glm::vec3(1.0f, 1.0f, 1.0f);
            
            // Tread Dimensions
            float width = 0.45f; 
            float height = 0.6f; 
            float beltThick = 0.15f; 
            float wheelSpacing = 0.75f;
            
            // 0. Inner Frame (Solid Filler)
            GameObject* frame = new GameObject(GameObject::CUBE);
            frame->Position = glm::vec3(0.0f, 0.0f, 0.0f);
            frame->Scale = glm::vec3(width * 0.6f, height * 0.7f, 1.6f); 
            frame->Color = glm::vec3(0.08f, 0.08f, 0.08f);
            treadGroup->AddChild(frame);

            // 1. Wheels (Inside details)
            for(int i=-1; i<=1; i++) {
                 GameObject* w = new GameObject(GameObject::CYLINDER);
                 w->Rotation = glm::vec3(0.0f, 0.0f, 90.0f); 
                 w->Position = glm::vec3(0.0f, -0.1f, (float)i * wheelSpacing); 
                 w->Scale = glm::vec3(0.25f, width * 0.9f, 0.25f); 
                 w->Color = glm::vec3(0.05f, 0.05f, 0.05f); 
                 treadGroup->AddChild(w);
            }
            
            // 2. The Belt (Black Rubber/Metal)
            glm::vec3 beltColor = glm::vec3(0.02f, 0.02f, 0.02f); // Black

            // Top Run (Flat)
            GameObject* top = new GameObject(GameObject::CUBE);
            top->Position = glm::vec3(0.0f, height/2 - beltThick/2, 0.0f);
            top->Scale = glm::vec3(width, beltThick, 1.6f); 
            top->Color = beltColor;
            treadGroup->AddChild(top);
            
            // Bottom Run (Flat)
            GameObject* bot = new GameObject(GameObject::CUBE);
            bot->Position = glm::vec3(0.0f, -height/2 + beltThick/2, 0.0f);
            bot->Scale = glm::vec3(width, beltThick, 1.6f);
            bot->Color = beltColor;
            treadGroup->AddChild(bot);
            
            // Front Curve (Cylinder to simulate wrapped belt)
            // Rotate 90 Z to make Width axis = Y (Cylinder Length)
            GameObject* front = new GameObject(GameObject::CYLINDER);
            front->Position = glm::vec3(0.0f, 0.0f, 0.8f); // Center of curve at end of flat
            front->Rotation = glm::vec3(0.0f, 0.0f, 90.0f); 
            front->Scale = glm::vec3(height/2, width, height/2); // Radius=Height/2, Length=Width
            front->Color = beltColor;
            treadGroup->AddChild(front);

            // Back Curve
            GameObject* back = new GameObject(GameObject::CYLINDER);
            back->Position = glm::vec3(0.0f, 0.0f, -0.8f); 
            back->Rotation = glm::vec3(0.0f, 0.0f, 90.0f);
            back->Scale = glm::vec3(height/2, width, height/2);
            back->Color = beltColor;
            treadGroup->AddChild(back);
            
            return treadGroup;
        };

        Root->AddChild(CreateTread(glm::vec3(-0.7f, 0.3f, 0.0f))); // Left
        Root->AddChild(CreateTread(glm::vec3(0.7f, 0.3f, 0.0f)));  // Right

        // --- 4. Neon Trim ---
        // Attached to Body usually, but for crisp shape attach to Root scaling? 
        // Let's attach to Root for perfect 1:1 control.
        GameObject* neonL = new GameObject(GameObject::CUBE);
        neonL->Position = glm::vec3(-0.7f, 0.65f, 0.0f); // Top ridge
        neonL->Scale = glm::vec3(0.1f, 0.05f, 1.8f); 
        neonL->Color = glm::vec3(0.0f, 1.0f, 1.0f); 
        Root->AddChild(neonL);

        GameObject* neonR = new GameObject(GameObject::CUBE);
        neonR->Position = glm::vec3(0.7f, 0.65f, 0.0f);
        neonR->Scale = glm::vec3(0.1f, 0.05f, 1.8f);
        neonR->Color = glm::vec3(0.0f, 1.0f, 1.0f);
        Root->AddChild(neonR);

        // --- 5. Turret ---
        // Attached to Root (to avoid Body squash). 
        // Positioned on top of Body (Body is 0.6 high, center at 0.3 -> Top at 0.6)
        Turret = new GameObject(GameObject::CUBE);
        Turret->Position = glm::vec3(0.0f, 0.9f, 0.0f); // 0.6 (Body Top) + 0.3 (Turret half-height)
        Turret->Scale = glm::vec3(0.8f, 0.5f, 1.0f); // Proportionate Turret
        Turret->Color = glm::vec3(0.1f, 0.1f, 0.18f); 
        Turret->Rotation = glm::vec3(0.0f, 180.0f, 0.0f); // Face forward with body
        Root->AddChild(Turret);
        
        // Turret Cap
        GameObject* cap = new GameObject(GameObject::CUBE);
        cap->Position = glm::vec3(0.0f, 0.3f, -0.2f);
        cap->Scale = glm::vec3(0.7f, 0.2f, 0.8f); // Rel to Turret
        cap->Color = glm::vec3(0.08f, 0.08f, 0.12f);
        Turret->AddChild(cap);

        // --- 6. Cannon ---
        Barrel = new GameObject(GameObject::CUBE); // Mantlet
        Barrel->Position = glm::vec3(0.0f, 0.1f, 0.6f); 
        Barrel->Rotation = glm::vec3(0.0f, 0.0f, 0.0f); 
        Barrel->Scale = glm::vec3(0.3f, 0.3f, 0.4f); 
        Barrel->Color = glm::vec3(0.2f, 0.2f, 0.25f);
        Turret->AddChild(Barrel);

        // Main Tube
        GameObject* tube = new GameObject(GameObject::CYLINDER);
        tube->Position = glm::vec3(0.0f, 0.0f, 1.0f); 
        tube->Rotation = glm::vec3(90.0f, 0.0f, 0.0f);
        tube->Scale = glm::vec3(0.15f, 1.6f, 0.15f); // Longer tube
        tube->Color = glm::vec3(0.3f, 0.3f, 0.35f);
        Barrel->AddChild(tube);
        
        // Muzzle
        GameObject* muzzle = new GameObject(GameObject::CUBE);
        muzzle->Position = glm::vec3(0.0f, 0.0f, 1.9f); 
        muzzle->Scale = glm::vec3(0.2f, 0.2f, 0.25f); 
        muzzle->Color = glm::vec3(0.1f, 0.1f, 0.1f);
        Barrel->AddChild(muzzle);
        
        // Ring
        GameObject* ring = new GameObject(GameObject::CYLINDER);
        ring->Position = glm::vec3(0.0f, 0.0f, 0.6f);
        ring->Rotation = glm::vec3(90.0f, 0.0f, 0.0f);
        ring->Scale = glm::vec3(0.18f, 0.1f, 0.18f);
        ring->Color = glm::vec3(0.0f, 1.0f, 1.0f);
        Barrel->AddChild(ring);

        // --- 7. Radar ---
        Radar = new GameObject(GameObject::CUBE); 
        Radar->Position = glm::vec3(0.4f, 0.45f, -0.35f); 
        Radar->Scale = glm::vec3(0.12f, 0.45f, 0.12f); 
        Radar->Color = glm::vec3(0.5f, 0.5f, 0.5f);
        Turret->AddChild(Radar);

        GameObject* dish = new GameObject(GameObject::CUBE);
        dish->Position = glm::vec3(0.0f, 0.25f, 0.0f);
        dish->Scale = glm::vec3(0.7f, 0.7f, 0.08f);
        dish->Color = glm::vec3(0.9f, 0.0f, 0.0f); 
        Radar->AddChild(dish);

        GameObject* rim = new GameObject(GameObject::CYLINDER);
        rim->Position = glm::vec3(0.0f, 0.25f, 0.05f);
        rim->Rotation = glm::vec3(90.0f, 0.0f, 0.0f);
        rim->Scale = glm::vec3(0.38f, 0.04f, 0.38f);
        rim->Color = glm::vec3(0.0f, 0.9f, 0.9f);
        Radar->AddChild(rim);

        GameObject* arm = new GameObject(GameObject::CUBE);
        arm->Position = glm::vec3(0.0f, 0.1f, 0.05f);
        arm->Scale = glm::vec3(0.08f, 0.25f, 0.08f);
        arm->Color = glm::vec3(0.4f, 0.4f, 0.4f);
        Radar->AddChild(arm);

        GameObject* antenna = new GameObject(GameObject::CUBE);
        antenna->Position = glm::vec3(0.0f, 0.45f, 0.08f);
        antenna->Scale = glm::vec3(0.03f, 0.18f, 0.03f);
        antenna->Color = glm::vec3(0.8f, 0.8f, 0.8f);
        Radar->AddChild(antenna);
    }

    ~Tank() {
        delete Root;
    }
    
    void Update(float deltaTime) {
        // Animate Radar
        if (Radar) {
            Radar->Rotation.y += 90.0f * deltaTime; // Spin!
        }

        if (InvincibleTimer > 0.0f) {
            InvincibleTimer -= deltaTime;
            if (InvincibleTimer < 0.0f) InvincibleTimer = 0.0f;
        }

        if (HitFlashTimer > 0.0f) {
            HitFlashTimer -= deltaTime;
            Root->SetEmissiveBoostRecursive(0.8f);
        } else if (InvincibleTimer > 0.0f) {
            Root->SetEmissiveBoostRecursive(0.45f);
        } else if (ShieldTimer > 0.0f) {
            Root->SetEmissiveBoostRecursive(0.3f);
        } else {
            Root->SetEmissiveBoostRecursive(0.0f);
        }

        if (SpeedBoostTimer > 0.0f) {
            SpeedBoostTimer -= deltaTime;
            if (SpeedBoostTimer < 0.0f) SpeedBoostTimer = 0.0f;
        }

        if (ShieldTimer > 0.0f) {
            ShieldTimer -= deltaTime;
            if (ShieldTimer < 0.0f) ShieldTimer = 0.0f;
        }

        if (RapidFireTimer > 0.0f) {
            RapidFireTimer -= deltaTime;
            if (RapidFireTimer <= 0.0f) {
                RapidFireTimer = 0.0f;
                ShotCooldownMultiplier = 1.0f;
                DamageMultiplier = 1.0f;
            }
        }

        // Update Projectiles
        for (size_t i = 0; i < Projectiles.size(); ) {
            Projectiles[i]->Update(deltaTime);
            if (!Projectiles[i]->IsActive) {
                Projectiles.erase(Projectiles.begin() + i);
                continue;
            }
            ++i;
        }
    }

    void ProcessKeyboard(GLFWwindow* window, float deltaTime) {
        // Move Logic
        float velocity = speed * deltaTime;
        if (SpeedBoostTimer > 0.0f) {
            velocity *= SpeedBoostMultiplier;
        }
        float rotation = rotSpeed * deltaTime;

        float rad = glm::radians(Root->Rotation.y);
        glm::vec3 forwardDir(-sin(rad), 0.0f, -cos(rad));
        
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            Root->Position += forwardDir * velocity;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            Root->Position -= forwardDir * velocity;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            Root->Rotation.y += rotation;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            Root->Rotation.y -= rotation;

        // Turret Logic
        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS)
            Turret->Rotation.y += rotation;
        if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS)
            Turret->Rotation.y -= rotation;

        // Barrel Elevation
        if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS)
            Barrel->Rotation.x -= rotation;
        if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS)
            Barrel->Rotation.x += rotation;

        // Clamp Barrel Elevation
        if (Barrel->Rotation.x < -45.0f) Barrel->Rotation.x = -45.0f;
        if (Barrel->Rotation.x > 5.0f) Barrel->Rotation.x = 5.0f;

        // Shoot Logic
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
            float currentTime = (float)glfwGetTime();
            float cooldown = ShotCooldownBase * ShotCooldownMultiplier;
            if (currentTime - lastShotTime > cooldown) { // Fire rate limit
                Shoot();
                lastShotTime = currentTime;
            }
        }

        Root->Position.x = std::max(-GameConstants::ArenaHalfExtent, std::min(GameConstants::ArenaHalfExtent, Root->Position.x));
        Root->Position.z = std::max(-GameConstants::ArenaHalfExtent, std::min(GameConstants::ArenaHalfExtent, Root->Position.z));
        Root->Position.y = 0.0f;
    }
    
    void Shoot() {
        // Calculate Muzzle Position and Direction
        // Need to combine transforms of Body -> Turret -> Barrel
        
        float bodyAngle = glm::radians(Root->Rotation.y);
        float turretAngle = glm::radians(Turret->Rotation.y);
        float totalYaw = bodyAngle + turretAngle;
        
        // Pivot is Barrel, but tube is horizontal by default now in my new code?
        // Wait, I set Barrel->Rotation to 0,0,0.
        // And GunTube is rotated 90 on X.
        // So Barrel->Rotation.x IS the pitch.
        
        float pitch = glm::radians(-Barrel->Rotation.x); // Pitch up is negative X rot in my logic usually?
        // Let's check controls: I/K modifies Barrel->Rotation.x.
        // If I press I, Rot.x decreases. Usually that means "Up" in OpenGL if Z is forward?
        // Let's stick to the previous math which worked: 
        // "pitch = glm::radians(90.0f - Barrel->Rotation.x)" was for a Vertical Cylinder.
        // NOW my Barrel is a Horizontal Cube pivot.
        
        // If Barrel is 0,0,0, it faces +Z (local).
        // If I rotate -45 on X, it points UP.
        
        pitch = glm::radians(-Barrel->Rotation.x);
        
        glm::vec3 dir;
        dir.x = sin(totalYaw) * cos(pitch);
        dir.y = sin(pitch); 
        dir.z = cos(totalYaw) * cos(pitch);
        dir = glm::normalize(dir);
        
        // Spawn pos: Approx at end of barrel
        // Body Pos + Up Offset + Direction * Length
        // Precise math is hard without full matrix hierarchy, but approx is fine.
        glm::vec3 spawnPos = Root->Position + glm::vec3(0, 0.8f, 0) + dir * 2.8f;
        
        float damage = 25.0f * DamageMultiplier;
        Projectiles.push_back(std::make_unique<Projectile>(spawnPos, dir, 15.0f, damage));
    }

    void Draw(Shader& shader) {
        Root->Draw(shader);
        for (auto& p : Projectiles) p->Draw(shader);
    }

    void Reset() {
        Root->Position = glm::vec3(0.0f);
        Root->Rotation = glm::vec3(0.0f);
        Turret->Rotation = glm::vec3(0.0f, 180.0f, 0.0f);
        Barrel->Rotation = glm::vec3(0.0f);
        Radar->Rotation = glm::vec3(0.0f);
        Health = 100;
        lastShotTime = 0.0f;
        HitFlashTimer = 0.0f;
        SpeedBoostTimer = 0.0f;
        Root->SetEmissiveBoostRecursive(0.0f);
        Projectiles.clear();
        ShieldTimer = 0.0f;
        InvincibleTimer = 0.0f;
        RapidFireTimer = 0.0f;
        ShotCooldownMultiplier = 1.0f;
        DamageMultiplier = 1.0f;
    }
};

#endif
