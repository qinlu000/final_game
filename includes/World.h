#ifndef WORLD_H
#define WORLD_H

#include "GameObject.h"
#include "Tank.h"
#include "Enemy.h"
#include <memory>
#include <random>
#include <vector>

struct Pickup {
    enum class Type { HEALTH, SPEED, RAPID_FIRE, SHIELD };
    std::unique_ptr<GameObject> Object;
    Type PickupType = Type::HEALTH;
    float LifeTime = 0.0f;
};

class World {
public:
    World();

    void Reset();
    void Update(float deltaTime);

    Tank& GetPlayer();
    const Tank& GetPlayer() const;
    const std::vector<std::unique_ptr<Enemy>>& GetEnemies() const;
    const std::vector<Pickup>& GetPickups() const;

    int GetScore() const;
    int GetWaveIndex() const;

private:
    void SpawnWave();
    void UpdatePickups(float deltaTime);
    void CheckCollisions();
    void CleanupEnemies();
    void TrySpawnPickup(glm::vec3 pos);
    void SpawnPickup(glm::vec3 pos, Pickup::Type type);
    int AliveEnemies() const;

    Tank player;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<Pickup> pickups;
    std::mt19937 rng;
    int score = 0;
    int waveIndex = 1;
    bool waveActive = false;
    float waveCooldown = 0.0f;
    float elapsedTime = 0.0f;
};

#endif
