#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "GameConstants.h"
#include "GameObject.h"
#include <cmath>

class Projectile {
public:
    GameObject* Object;
    glm::vec3 Velocity;
    float LifeTime;
    bool IsActive;
    float Damage;

    Projectile(glm::vec3 position, glm::vec3 direction, float speed, float damage = 10.0f) {
        Object = new GameObject(GameObject::CUBE);
        Object->Position = position;
        Object->Scale = glm::vec3(0.1f, 0.1f, 0.4f); // Longer in Z
        Object->Color = glm::vec3(1.0f, 0.2f, 0.2f); // Red Neon
        Object->EmissiveBoost = 0.8f;
        
        // Orient projectile to face direction
        // (Simplified: assuming direction is roughly horizontal or we just trust the particle)
        // For accurate rotation, we'd need lookAt or quat. 
        // Let's just keep it simple: it's a glowing ball/box.
        Object->Shape = GameObject::CUBE; 
        
        Velocity = glm::normalize(direction) * speed;
        LifeTime = 3.0f; // 3 seconds
        IsActive = true;
        Damage = damage;
    }

    ~Projectile() {
        delete Object;
    }

    void Update(float deltaTime) {
        if (!IsActive) return;
        
        Object->Position += Velocity * deltaTime;
        LifeTime -= deltaTime;
        
        if (LifeTime <= 0.0f) {
            IsActive = false;
        }
        
        // Simple floor bouncing or collision check could go here
        if (Object->Position.y < 0.0f) {
            IsActive = false; // Hit floor
        }

        if (std::abs(Object->Position.x) > GameConstants::ProjectileKillExtent ||
            std::abs(Object->Position.z) > GameConstants::ProjectileKillExtent) {
            IsActive = false;
        }
    }

    void Draw(Shader& shader) {
        if (IsActive)
            Object->Draw(shader);
    }
};

#endif
