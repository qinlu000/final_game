#include "World.h"
#include "GameConstants.h"

#include <algorithm>
#include <cmath>

World::World() : rng(std::random_device{}()) {
    Reset();
}

void World::Reset() {
    player.Reset();
    enemies.clear();
    pickups.clear();
    score = 0;
    waveIndex = 1;
    waveActive = false;
    waveCooldown = 0.0f;
    elapsedTime = 0.0f;
}

void World::Update(float deltaTime) {
    elapsedTime += deltaTime;

    player.Update(deltaTime);
    for (auto& enemy : enemies) {
        enemy->Update(player.Root->Position, deltaTime);
    }

    CheckCollisions();

    for (auto& enemy : enemies) {
        if (!enemy->IsAlive && !enemy->HasDroppedPickup) {
            score += 100;
            TrySpawnPickup(enemy->Root->Position);
            enemy->HasDroppedPickup = true;
        }
    }

    UpdatePickups(deltaTime);
    CleanupEnemies();

    if (waveActive && AliveEnemies() == 0) {
        waveActive = false;
        waveCooldown = 3.0f;
        waveIndex++;
    }

    if (!waveActive) {
        waveCooldown -= deltaTime;
        if (waveCooldown <= 0.0f) {
            SpawnWave();
            waveActive = true;
            waveCooldown = 0.0f;
        }
    }
}

Tank& World::GetPlayer() {
    return player;
}

const Tank& World::GetPlayer() const {
    return player;
}

const std::vector<std::unique_ptr<Enemy>>& World::GetEnemies() const {
    return enemies;
}

const std::vector<Pickup>& World::GetPickups() const {
    return pickups;
}

int World::GetScore() const {
    return score;
}

int World::GetWaveIndex() const {
    return waveIndex;
}

void World::SpawnWave() {
    float twoPi = 6.283185f;
    std::uniform_real_distribution<float> fullAngleDist(0.0f, twoPi);
    float inner = 20.0f + waveIndex * 1.4f;
    float outer = inner + 10.0f;
    const float maxOuter = GameConstants::ArenaSpawnMaxRadius;
    if (outer > maxOuter) {
        float shift = outer - maxOuter;
        outer -= shift;
        inner -= shift;
    }
    inner = std::max(GameConstants::ArenaSpawnMinRadius, inner);
    outer = std::max(inner + 2.0f, std::min(maxOuter, outer));
    std::uniform_real_distribution<float> radiusDist(inner, outer);

    int count = 3 + waveIndex * 2;
    if (count > 18) count = 18;

    float playerYaw = glm::radians(player.Root->Rotation.y);
    glm::vec3 forward(-std::sin(playerYaw), 0.0f, -std::cos(playerYaw));
    float forwardAngle = std::atan2(forward.x, forward.z);
    float frontSpread = glm::radians(55.0f);
    std::uniform_real_distribution<float> frontOffset(-frontSpread, frontSpread);
    std::uniform_real_distribution<float> frontChance(0.0f, 1.0f);

    for (int i = 0; i < count; ++i) {
        float angle = (frontChance(rng) < 0.85f) ? (forwardAngle + frontOffset(rng)) : fullAngleDist(rng);
        float radius = radiusDist(rng);
        glm::vec3 pos(radius * std::cos(angle), 0.0f, radius * std::sin(angle));

        Enemy::Type type = Enemy::Type::SENTRY;
        std::uniform_int_distribution<int> typeDist(0, 99);
        int roll = typeDist(rng);
        if (waveIndex >= 5) {
            if (roll < 40) type = Enemy::Type::SENTRY;
            else if (roll < 75) type = Enemy::Type::RUSHER;
            else type = Enemy::Type::SNIPER;
        } else if (waveIndex >= 3) {
            if (roll < 55) type = Enemy::Type::SENTRY;
            else if (roll < 80) type = Enemy::Type::RUSHER;
            else type = Enemy::Type::SNIPER;
        } else if (waveIndex >= 2) {
            type = (roll < 70) ? Enemy::Type::SENTRY : Enemy::Type::RUSHER;
        }

        enemies.push_back(std::make_unique<Enemy>(pos, type));
    }
}

void World::UpdatePickups(float deltaTime) {
    for (size_t i = 0; i < pickups.size(); ) {
        Pickup& pickup = pickups[i];
        if (!pickup.Object) {
            pickups.erase(pickups.begin() + i);
            continue;
        }

        pickup.LifeTime -= deltaTime;
        pickup.Object->Rotation.y += 90.0f * deltaTime;
        pickup.Object->Position.y = 0.6f + std::sin(elapsedTime * 2.0f) * 0.1f;

        glm::vec3 d = pickup.Object->Position - player.Root->Position;
        float dist2 = glm::dot(d, d);
        if (dist2 < (1.5f * 1.5f)) {
            switch (pickup.PickupType) {
                case Pickup::Type::HEALTH:
                    player.Heal(25);
                    break;
                case Pickup::Type::SPEED:
                    player.ApplySpeedBoost(6.0f, 1.8f);
                    break;
                case Pickup::Type::RAPID_FIRE:
                    player.ApplyRapidFire(6.0f, 0.45f, 0.7f);
                    break;
                case Pickup::Type::SHIELD:
                    player.ApplyShield(6.0f, 0.4f);
                    break;
            }
            pickups.erase(pickups.begin() + i);
            continue;
        }

        if (pickup.LifeTime <= 0.0f) {
            pickups.erase(pickups.begin() + i);
            continue;
        }

        ++i;
    }
}

void World::CheckCollisions() {
    for (auto& enemy : enemies) {
        for (auto& p : enemy->Projectiles) {
            if (!p->IsActive) continue;
            glm::vec3 d = p->Object->Position - player.Root->Position;
            float dist2 = glm::dot(d, d);
            if (dist2 < (2.0f * 2.0f)) {
                player.TakeDamage(static_cast<int>(std::round(p->Damage)));
                p->IsActive = false;
            }
        }
    }

    for (auto& p : player.Projectiles) {
        if (!p->IsActive) continue;
        for (auto& enemy : enemies) {
            if (!enemy->IsAlive) continue;
            glm::vec3 d = p->Object->Position - enemy->Root->Position;
            float dist2 = glm::dot(d, d);
            if (dist2 < (2.5f * 2.5f)) {
                enemy->TakeDamage(p->Damage);
                p->IsActive = false;
                break;
            }
        }
    }
}

void World::CleanupEnemies() {
    for (size_t i = 0; i < enemies.size(); ) {
        if (!enemies[i]->IsAlive && enemies[i]->Projectiles.empty()) {
            enemies.erase(enemies.begin() + i);
            continue;
        }
        ++i;
    }
}

void World::TrySpawnPickup(glm::vec3 pos) {
    std::uniform_real_distribution<float> chanceDist(0.0f, 1.0f);
    if (chanceDist(rng) > 0.35f) return;

    std::uniform_int_distribution<int> typeDist(0, 99);
    int roll = typeDist(rng);
    if (roll < 40) {
        SpawnPickup(pos, Pickup::Type::HEALTH);
    } else if (roll < 65) {
        SpawnPickup(pos, Pickup::Type::SPEED);
    } else if (roll < 85) {
        SpawnPickup(pos, Pickup::Type::RAPID_FIRE);
    } else {
        SpawnPickup(pos, Pickup::Type::SHIELD);
    }
}

void World::SpawnPickup(glm::vec3 pos, Pickup::Type type) {
    Pickup pickup;
    pickup.PickupType = type;
    pickup.LifeTime = 12.0f;
    pickup.Object = std::make_unique<GameObject>(GameObject::CYLINDER);
    pickup.Object->Position = pos + glm::vec3(0.0f, 0.6f, 0.0f);
    pickup.Object->Scale = glm::vec3(0.3f, 0.2f, 0.3f);
    pickup.Object->Rotation = glm::vec3(90.0f, 0.0f, 0.0f);
    pickup.Object->EmissiveBoost = 0.9f;

    switch (type) {
        case Pickup::Type::HEALTH:
            pickup.Object->Color = glm::vec3(0.2f, 1.0f, 0.2f);
            break;
        case Pickup::Type::SPEED:
            pickup.Object->Color = glm::vec3(1.0f, 0.8f, 0.1f);
            break;
        case Pickup::Type::RAPID_FIRE:
            pickup.Object->Color = glm::vec3(1.0f, 0.2f, 0.8f);
            break;
        case Pickup::Type::SHIELD:
            pickup.Object->Color = glm::vec3(0.2f, 0.7f, 1.0f);
            break;
    }

    pickups.push_back(std::move(pickup));
}

int World::AliveEnemies() const {
    int count = 0;
    for (const auto& enemy : enemies) {
        if (enemy->IsAlive) count++;
    }
    return count;
}
