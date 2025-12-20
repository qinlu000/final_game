#ifndef ENEMY_H
#define ENEMY_H

#include "GameObject.h"
#include "Projectile.h"
#include <glm/glm.hpp>
#include <vector>

class Enemy {
public:
    GameObject* Root;   // Base
    GameObject* Turret; // Rotates to face player
    GameObject* Barrel; // Child
    
    bool IsAlive;
    float Health;
    float HitFlashTimer = 0.0f;
    bool HasDroppedPickup = false;
    
    // Shooting
    std::vector<Projectile*> Projectiles;
    float lastShotTime = 0.0f;
    float shotCooldown = 2.0f;

    Enemy(glm::vec3 position) {
        IsAlive = true;
        Health = 100.0f; // 4 shots to kill

        // 1. Base (Static)
        Root = new GameObject(GameObject::CUBE);
        Root->Position = position;
        Root->Scale = glm::vec3(2.0f, 2.0f, 2.0f); // Cube Block
        Root->Color = glm::vec3(0.5f, 0.0f, 0.0f); // Dark Red

        // 2. Turret (Rotates)
        Turret = new GameObject(GameObject::CUBE);
        Turret->Position = glm::vec3(0.0f, 1.0f, 0.0f);
        Turret->Scale = glm::vec3(1.0f, 0.8f, 1.0f);
        Turret->Color = glm::vec3(1.0f, 0.0f, 0.0f); // Bright Red
        Root->AddChild(Turret);

        // 3. Barrel
        Barrel = new GameObject(GameObject::CYLINDER);
        Barrel->Position = glm::vec3(0.0f, 0.0f, 0.6f);
        Barrel->Rotation = glm::vec3(90.0f, 0.0f, 0.0f);
        Barrel->Scale = glm::vec3(0.15f, 1.5f, 0.15f);
        Barrel->Color = glm::vec3(1.0f, 0.5f, 0.0f); // Orange
        Turret->AddChild(Barrel);
    }

    ~Enemy() {
        delete Root;
        for(auto p : Projectiles) delete p;
    }

    // Simple AI: Look at target (Player)
    void Update(glm::vec3 targetPos, float deltaTime) {
        // 1. Update Projectiles (Must run even if dead!)
        for (int i = 0; i < Projectiles.size(); i++) {
            Projectiles[i]->Update(deltaTime);
            if (!Projectiles[i]->IsActive) {
                delete Projectiles[i];
                Projectiles.erase(Projectiles.begin() + i);
                i--;
            }
        }

        if (HitFlashTimer > 0.0f) {
            HitFlashTimer -= deltaTime;
            Root->SetEmissiveBoostRecursive(0.8f);
        } else {
            Root->SetEmissiveBoostRecursive(0.0f);
        }

        if (!IsAlive) return;

        glm::vec3 dir = glm::normalize(targetPos - Root->Position);
        // Calculate Yaw (Rotation around Y)
        float angle = atan2(dir.x, dir.z); // Result in radians
        float degrees = glm::degrees(angle);
        
        // Update Turret Rotation
        Turret->Rotation.y = degrees;
        
        // Shoot at Player if close
        float dist = glm::length(targetPos - Root->Position);
        lastShotTime += deltaTime;
        if (dist < 30.0f && lastShotTime > shotCooldown) {
            Shoot(dir);
            lastShotTime = 0.0f;
        }
    }
    
    void Shoot(glm::vec3 dir) {
        // Spawn slightly in front
        glm::vec3 spawnPos = Root->Position + glm::vec3(0, 0.5f, 0) + dir * 2.0f;
        Projectile* proj = new Projectile(spawnPos, dir, 10.0f);
        proj->Object->Color = glm::vec3(1.0f, 0.5f, 0.0f);
        // Enemy bullets are slower but maybe brighter/different color?
        // (Color is handled in shader via logic or add color prop to Projectile later)
        Projectiles.push_back(proj);
    }

    bool CheckCollision(glm::vec3 point) {
        if (!IsAlive) return false;
        
        // Simple sphere check with radius 1.5
        float dist = glm::distance(point, Root->Position);
        return dist < 2.0f; // Approx hitbox
    }

    void TakeDamage(float amount) {
        Health -= amount;
        HitFlashTimer = 0.15f;
        // Visual flash?
        if (Health <= 0) {
            IsAlive = false;
            // Hide mesh
            Root->Scale = glm::vec3(0.0f);
            Root->SetEmissiveBoostRecursive(0.0f);
        }
    }

    void Draw(Shader& shader) {
        if (IsAlive)
            Root->Draw(shader);
        for(auto p : Projectiles) p->Draw(shader);
    }
};

#endif
