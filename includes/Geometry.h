#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <glad/glad.h>
#include <vector>
#include <cmath>

// A static singleton-like class to manage primitive geometries
class Geometry {
public:
    // Render a 1x1x1 cube centered at origin
    static void renderCube() {
        if (cubeVAO == 0) initCube();
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
    }

    // Render a cylinder with radius 1, height 1, centered at origin (height along Y)
    static void renderCylinder() {
        if (cylinderVAO == 0) initCylinder();
        glBindVertexArray(cylinderVAO);
        glDrawArrays(GL_TRIANGLES, 0, cylinderIndexCount);
        glBindVertexArray(0);
    }

    // Render a 1x1 quad flat on XZ plane (useful for floor)
    static void renderPlane() {
        if (planeVAO == 0) initPlane();
        glBindVertexArray(planeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
    }

private:
    static unsigned int cubeVAO, cubeVBO;
    static unsigned int cylinderVAO, cylinderVBO;
    static unsigned int planeVAO, planeVBO;
    static unsigned int cylinderIndexCount;

    static void initCube() {
        float vertices[] = {
            // position          // normal           // texture coords
            // Back face
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
            // Front face
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
            // Left face
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
            -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
            -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
            // Right face
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
             0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
            // Bottom face
            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
            -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
            // Top face
            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f
        };
        glGenVertexArrays(1, &cubeVAO);
        glGenBuffers(1, &cubeVBO);
        glBindVertexArray(cubeVAO);
        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        // Position
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        // Normal
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        // TexCoord
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindVertexArray(0);
    }

    static void initCylinder() {
        // Procedurally generate a cylinder (approx 32 segments)
        std::vector<float> data;
        int segments = 32;
        float radius = 0.5f;
        float height = 1.0f;
        
        // Helper to push vertex
        auto pushVert = [&](float x, float y, float z, float nx, float ny, float nz, float u, float v){
            data.push_back(x); data.push_back(y); data.push_back(z);
            data.push_back(nx); data.push_back(ny); data.push_back(nz);
            data.push_back(u); data.push_back(v);
        };

        // Side faces
        for(int i=0; i<segments; ++i) {
            float theta = (float)i / segments * 2.0f * 3.14159f;
            float nextTheta = (float)(i+1) / segments * 2.0f * 3.14159f;
            
            float x = cos(theta) * radius;
            float z = sin(theta) * radius;
            float nx = cos(nextTheta) * radius;
            float nz = sin(nextTheta) * radius;

            // 2 triangles per segment
            // Top Left
            pushVert(x, height/2, z, x, 0, z, (float)i/segments, 1.0f); 
            // Bottom Left
            pushVert(x, -height/2, z, x, 0, z, (float)i/segments, 0.0f);
            // Bottom Right
            pushVert(nx, -height/2, nz, nx, 0, nz, (float)(i+1)/segments, 0.0f);

            // Top Left
            pushVert(x, height/2, z, x, 0, z, (float)i/segments, 1.0f);
            // Bottom Right
            pushVert(nx, -height/2, nz, nx, 0, nz, (float)(i+1)/segments, 0.0f);
            // Top Right
            pushVert(nx, height/2, nz, nx, 0, nz, (float)(i+1)/segments, 1.0f);
        }
        
        // TODO: Caps (Top/Bottom circles) - Skipping for now as tanks mostly view from side

        glGenVertexArrays(1, &cylinderVAO);
        glGenBuffers(1, &cylinderVBO);
        glBindVertexArray(cylinderVAO);
        glBindBuffer(GL_ARRAY_BUFFER, cylinderVBO);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        
        cylinderIndexCount = data.size() / 8;
        glBindVertexArray(0);
    }
    
    static void initPlane() {
        float vertices[] = {
             50.0f, 0.0f,  50.0f,  0.0f, 1.0f, 0.0f,  50.0f, 0.0f,
            -50.0f, 0.0f,  50.0f,  0.0f, 1.0f, 0.0f,   0.0f, 0.0f,
            -50.0f, 0.0f, -50.0f,  0.0f, 1.0f, 0.0f,   0.0f, 50.0f,

             50.0f, 0.0f,  50.0f,  0.0f, 1.0f, 0.0f,  50.0f, 0.0f,
            -50.0f, 0.0f, -50.0f,  0.0f, 1.0f, 0.0f,   0.0f, 50.0f,
             50.0f, 0.0f, -50.0f,  0.0f, 1.0f, 0.0f,  50.0f, 50.0f
        };
        glGenVertexArrays(1, &planeVAO);
        glGenBuffers(1, &planeVBO);
        glBindVertexArray(planeVAO);
        glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindVertexArray(0);
    }
};

// Define static members
inline unsigned int Geometry::cubeVAO = 0;
inline unsigned int Geometry::cubeVBO = 0;
inline unsigned int Geometry::cylinderVAO = 0;
inline unsigned int Geometry::cylinderVBO = 0;
inline unsigned int Geometry::planeVAO = 0;
inline unsigned int Geometry::planeVBO = 0;
inline unsigned int Geometry::cylinderIndexCount = 0;

#endif
