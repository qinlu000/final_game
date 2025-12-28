#ifndef ENEMY_H
#define ENEMY_H

#include "GameConstants.h"
#include "GameObject.h"
#include "Projectile.h"
#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include <algorithm>
#include <cmath>

class Enemy {
public:
    enum class Type { SENTRY, RUSHER, SNIPER };

    GameObject* Root;   // Base
    GameObject* Turret; // Rotates to face player
    GameObject* Barrel; // Child

    bool IsAlive;
    float Health;
    float HitFlashTimer = 0.0f;
    bool HasDroppedPickup = false;

    Type EnemyType;
    float MoveSpeed = 0.0f;
    float ShotCooldown = 2.0f;
    float ProjectileSpeed = 10.0f;
    float ProjectileDamage = 10.0f;
    float ShootRange = 30.0f;
    float PreferredRange = 12.0f;

    // Shooting
    std::vector<std::unique_ptr<Projectile>> Projectiles;
    float lastShotTime = 0.0f;

    Enemy(glm::vec3 position, Type type = Type::SENTRY) : EnemyType(type) {
        IsAlive = true;
        Health = 100.0f; // 4 shots to kill

        Root = new GameObject(GameObject::EMPTY);
        Root->Position = position;
        Root->Scale = glm::vec3(1.0f);

        GameObject* base = new GameObject(GameObject::CUBE);
        base->Position = glm::vec3(0.0f, 0.3f, 0.0f);
        base->Scale = glm::vec3(1.6f, 0.6f, 2.2f);
        base->Color = glm::vec3(0.35f, 0.05f, 0.05f);
        Root->AddChild(base);

        GameObject* leftTrack = new GameObject(GameObject::CUBE);
        leftTrack->Position = glm::vec3(-0.95f, 0.35f, 0.0f);
        leftTrack->Scale = glm::vec3(0.35f, 0.5f, 2.4f);
        leftTrack->Color = glm::vec3(0.08f, 0.08f, 0.08f);
        Root->AddChild(leftTrack);

        GameObject* rightTrack = new GameObject(GameObject::CUBE);
        rightTrack->Position = glm::vec3(0.95f, 0.35f, 0.0f);
        rightTrack->Scale = glm::vec3(0.35f, 0.5f, 2.4f);
        rightTrack->Color = glm::vec3(0.08f, 0.08f, 0.08f);
        Root->AddChild(rightTrack);

        GameObject* topPlate = new GameObject(GameObject::CUBE);
        topPlate->Position = glm::vec3(0.0f, 0.85f, 0.0f);
        topPlate->Scale = glm::vec3(1.2f, 0.25f, 1.5f);
        topPlate->Color = glm::vec3(0.2f, 0.05f, 0.05f);
        Root->AddChild(topPlate);

        GameObject* frontPlate = new GameObject(GameObject::CUBE);
        frontPlate->Position = glm::vec3(0.0f, 0.5f, 1.15f);
        frontPlate->Scale = glm::vec3(1.2f, 0.35f, 0.25f);
        frontPlate->Color = glm::vec3(0.4f, 0.08f, 0.08f);
        Root->AddChild(frontPlate);

        GameObject* neonL = new GameObject(GameObject::CUBE);
        neonL->Position = glm::vec3(-0.85f, 0.75f, 0.0f);
        neonL->Scale = glm::vec3(0.05f, 0.05f, 2.0f);
        neonL->Color = glm::vec3(0.8f, 0.1f, 0.1f);
        neonL->EmissiveBoost = 0.5f;
        Root->AddChild(neonL);

        GameObject* neonR = new GameObject(GameObject::CUBE);
        neonR->Position = glm::vec3(0.85f, 0.75f, 0.0f);
        neonR->Scale = glm::vec3(0.05f, 0.05f, 2.0f);
        neonR->Color = glm::vec3(0.8f, 0.1f, 0.1f);
        neonR->EmissiveBoost = 0.5f;
        Root->AddChild(neonR);

        Turret = new GameObject(GameObject::CUBE);
        Turret->Position = glm::vec3(0.0f, 1.25f, 0.0f);
        Turret->Scale = glm::vec3(0.9f, 0.5f, 0.9f);
        Turret->Color = glm::vec3(0.7f, 0.1f, 0.1f);
        Root->AddChild(Turret);

        Barrel = new GameObject(GameObject::CYLINDER);
        Barrel->Position = glm::vec3(0.0f, 0.0f, 0.85f);
        Barrel->Rotation = glm::vec3(90.0f, 0.0f, 0.0f);
        Barrel->Scale = glm::vec3(0.18f, 1.35f, 0.18f);
        Barrel->Color = glm::vec3(1.0f, 0.5f, 0.0f);
        Turret->AddChild(Barrel);

        GameObject* muzzle = new GameObject(GameObject::CUBE);
        muzzle->Position = glm::vec3(0.0f, 0.0f, 1.15f);
        muzzle->Scale = glm::vec3(0.22f, 0.22f, 0.3f);
        muzzle->Color = glm::vec3(0.2f, 0.2f, 0.2f);
        Turret->AddChild(muzzle);

        GameObject* sensor = new GameObject(GameObject::CUBE);
        sensor->Position = glm::vec3(0.25f, 0.25f, -0.25f);
        sensor->Scale = glm::vec3(0.18f, 0.18f, 0.18f);
        sensor->Color = glm::vec3(0.9f, 0.2f, 0.2f);
        sensor->EmissiveBoost = 0.4f;
        Turret->AddChild(sensor);

        if (EnemyType == Type::RUSHER) {
            MoveSpeed = 2.5f;
            ShotCooldown = 1.4f;
            ProjectileSpeed = 9.0f;
            ProjectileDamage = 8.0f;
            ShootRange = 22.0f;
            PreferredRange = 8.0f;
            base->Color = glm::vec3(0.55f, 0.15f, 0.05f);
            topPlate->Color = glm::vec3(0.4f, 0.12f, 0.04f);
            frontPlate->Color = glm::vec3(0.7f, 0.2f, 0.05f);
            Turret->Color = glm::vec3(1.0f, 0.35f, 0.1f);
            Barrel->Color = glm::vec3(1.0f, 0.55f, 0.2f);
            neonL->Color = glm::vec3(1.0f, 0.35f, 0.1f);
            neonR->Color = glm::vec3(1.0f, 0.35f, 0.1f);
            sensor->Color = glm::vec3(1.0f, 0.5f, 0.2f);
        } else if (EnemyType == Type::SNIPER) {
            MoveSpeed = 1.2f;
            ShotCooldown = 2.8f;
            ProjectileSpeed = 16.0f;
            ProjectileDamage = 16.0f;
            ShootRange = 38.0f;
            PreferredRange = 22.0f;
            base->Color = glm::vec3(0.1f, 0.2f, 0.6f);
            topPlate->Color = glm::vec3(0.15f, 0.3f, 0.7f);
            frontPlate->Color = glm::vec3(0.1f, 0.35f, 0.8f);
            Turret->Color = glm::vec3(0.2f, 0.55f, 1.0f);
            Barrel->Color = glm::vec3(0.2f, 0.7f, 1.0f);
            neonL->Color = glm::vec3(0.2f, 0.7f, 1.0f);
            neonR->Color = glm::vec3(0.2f, 0.7f, 1.0f);
            sensor->Color = glm::vec3(0.3f, 0.8f, 1.0f);
        }
    }

    ~Enemy() {
        delete Root;
    }

    void Update(glm::vec3 targetPos, float deltaTime) {
        for (size_t i = 0; i < Projectiles.size(); ) {
            Projectiles[i]->Update(deltaTime);
            if (!Projectiles[i]->IsActive) {
                Projectiles.erase(Projectiles.begin() + i);
                continue;
            }
            ++i;
        }

        if (HitFlashTimer > 0.0f) {
            HitFlashTimer -= deltaTime;
            Root->SetEmissiveBoostRecursive(0.8f);
        } else {
            Root->SetEmissiveBoostRecursive(0.0f);
        }

        if (!IsAlive) return;

        glm::vec3 toTarget = targetPos - Root->Position;
        float dist = glm::length(toTarget);
        glm::vec3 dir = (dist > 0.001f) ? (toTarget / dist) : glm::vec3(0.0f, 0.0f, 1.0f);
        float angle = atan2(dir.x, dir.z);
        float degrees = glm::degrees(angle);
        Turret->Rotation.y = degrees;

        if (EnemyType == Type::RUSHER && dist > PreferredRange) {
            Root->Position += dir * MoveSpeed * deltaTime;
        } else if (EnemyType == Type::SNIPER) {
            if (dist < PreferredRange) {
                Root->Position -= dir * MoveSpeed * deltaTime;
            } else if (dist > PreferredRange + 6.0f) {
                Root->Position += dir * (MoveSpeed * 0.5f) * deltaTime;
            }
        }

        Root->Position.x = std::max(-GameConstants::ArenaHalfExtent, std::min(GameConstants::ArenaHalfExtent, Root->Position.x));
        Root->Position.z = std::max(-GameConstants::ArenaHalfExtent, std::min(GameConstants::ArenaHalfExtent, Root->Position.z));
        Root->Position.y = 0.0f;

        lastShotTime += deltaTime;
        if (dist < ShootRange && lastShotTime > ShotCooldown) {
            Shoot(dir);
            lastShotTime = 0.0f;
        }
    }

    void Shoot(glm::vec3 dir) {
        glm::vec3 spawnPos = Root->Position + glm::vec3(0, 0.5f, 0) + dir * 2.0f;
        auto proj = std::make_unique<Projectile>(spawnPos, dir, ProjectileSpeed, ProjectileDamage);
        proj->Object->Color = Barrel->Color;
        Projectiles.push_back(std::move(proj));
    }

    bool CheckCollision(glm::vec3 point) {
        if (!IsAlive) return false;
        glm::vec3 d = point - Root->Position;
        float dist2 = glm::dot(d, d);
        return dist2 < (2.0f * 2.0f);
    }

    void TakeDamage(float amount) {
        Health -= amount;
        HitFlashTimer = 0.15f;
        if (Health <= 0) {
            IsAlive = false;
            Root->Scale = glm::vec3(0.0f);
            Root->SetEmissiveBoostRecursive(0.0f);
        }
    }

    void Draw(Shader& shader) {
        if (IsAlive)
            Root->Draw(shader);
        for (auto& p : Projectiles) p->Draw(shader);
    }
};

#endif
