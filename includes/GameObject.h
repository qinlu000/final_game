#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include "Shader.h"
#include "Geometry.h"

class GameObject {
public:
    // Transform
    glm::vec3 Position;
    glm::vec3 Rotation; // Euler angles in degrees
    glm::vec3 Scale;
    glm::vec3 Color;    // Neon color
    float EmissiveBoost;
    float SpecularStrength;
    float Shininess;

    // Optional texture (shared sampler2D diffuseMap at texture unit 0)
    bool UseTexture = false;
    unsigned int Texture = 0;
    glm::vec2 TexScale = glm::vec2(1.0f, 1.0f);

    // Hierarchy
    GameObject* Parent;
    std::vector<GameObject*> Children;

    // Type definition (for simple rendering shape selection)
    enum ShapeType { CUBE, CYLINDER, EMPTY };
    ShapeType Shape;

    GameObject(ShapeType shape = EMPTY) 
        : Position(0.0f),
          Rotation(0.0f),
          Scale(1.0f),
          Color(1.0f),
          EmissiveBoost(0.0f),
          SpecularStrength(0.3f),
          Shininess(32.0f),
          Parent(nullptr),
          Shape(shape) {}

    virtual ~GameObject() {
        for (auto child : Children) {
            delete child;
        }
    }

    void AddChild(GameObject* child) {
        child->Parent = this;
        Children.push_back(child);
    }

    void SetEmissiveBoostRecursive(float value) {
        EmissiveBoost = value;
        for (auto child : Children) {
            child->SetEmissiveBoostRecursive(value);
        }
    }

    // Update logic (can be overridden)
    virtual void Update(float deltaTime) {
        for (auto child : Children) {
            child->Update(deltaTime);
        }
    }

    // Draw self and children
    void Draw(Shader& shader, glm::mat4 parentModel = glm::mat4(1.0f)) {
        // 1. Calculate Local Model Matrix
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, Position);
        model = glm::rotate(model, glm::radians(Rotation.y), glm::vec3(0, 1, 0)); // Yaw
        model = glm::rotate(model, glm::radians(Rotation.x), glm::vec3(1, 0, 0)); // Pitch
        model = glm::rotate(model, glm::radians(Rotation.z), glm::vec3(0, 0, 1)); // Roll
        model = glm::scale(model, Scale);

        // 2. Combine with Parent
        glm::mat4 globalModel = parentModel * model;

        // 3. Render Self
        if (Shape != EMPTY) {
            shader.setMat4("model", globalModel);
            shader.setVec3("objectColor", Color);
            shader.setFloat("emissiveBoost", EmissiveBoost);
            shader.setFloat("materialSpecular", SpecularStrength);
            shader.setFloat("materialShininess", Shininess);
            shader.setVec2("texScale", TexScale);
            shader.setBool("useTexture", UseTexture && Texture != 0);
            if (UseTexture && Texture != 0) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, Texture);
            }
            
            if (Shape == CUBE) Geometry::renderCube();
            else if (Shape == CYLINDER) Geometry::renderCylinder();
        }

        // 4. Render Children
        // Note: We pass the UN-SCALED parent matrix if we want independent scaling, 
        // but standard scene graphs propagate scale. 
        // For tanks, we usually want parts to scale together.
        for (auto child : Children) {
            child->Draw(shader, globalModel);
        }
    }
};

#endif
