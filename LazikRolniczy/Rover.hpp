#pragma once
#include "ObjLoader.hpp"
#include <cmath>
#include <limits>

class Rover {
public:
    std::vector<Mesh> parts;
    std::vector<bool> isWheel;
    glm::vec3 position{ 0.0f };
    float headingAngle = 0.0f;
    float wheelSpin = 0.0f;

    explicit Rover(const std::string& objPath) {
        parts = ObjLoader::load(objPath);
        isWheel.resize(parts.size(), false);
        if (parts.empty()) return;

        float minY = std::numeric_limits<float>::max();
        float maxY = std::numeric_limits<float>::lowest();
        float maxAbsZ = 0.0f;

        for (const auto& p : parts) {
            for (const auto& v : p.vertices) {
                minY = std::min(minY, p.pivot.y + v.position.y);
                maxY = std::max(maxY, p.pivot.y + v.position.y);
                maxAbsZ = std::max(maxAbsZ, std::abs(p.pivot.z + v.position.z));
            }
        }
        position.y = -minY;
        float height = maxY - minY;

        for (size_t i = 0; i < parts.size(); ++i) {
            glm::vec3 minB(0.0f), maxB(0.0f);
            for (const auto& v : parts[i].vertices) {
                minB = glm::min(minB, v.position);
                maxB = glm::max(maxB, v.position);
            }
            glm::vec3 size = maxB - minB;
            bool outer = std::abs(parts[i].pivot.z) > maxAbsZ * 0.65f;
            bool ground = (parts[i].pivot.y + minB.y) <= minY + height * 0.05f;
            bool disc = size.y > height * 0.15f && size.z < size.x * 0.8f;

            if (parts[i].name.find("Cylinder") != std::string::npos && outer && ground && disc) {
                isWheel[i] = true;
                parts[i].color = glm::vec3(0.16f, 0.16f, 0.18f);
            }
            else {
                parts[i].color = glm::vec3(0.75f, 0.60f, 0.20f);
            }
        }
    }

    void setTextures(GLuint bodyTex, GLuint wheelTex) {
        for (size_t i = 0; i < parts.size(); ++i)
            parts[i].texture = isWheel[i] ? wheelTex : bodyTex;
    }

    void move(float dist) {
        float rad = glm::radians(headingAngle);
        position.x -= std::sin(rad) * dist;
        position.z -= std::cos(rad) * dist;
        wheelSpin += dist * 80.0f;
        for (size_t i = 0; i < parts.size(); ++i)
            if (isWheel[i]) parts[i].localRotation.z = wheelSpin;
    }

    void draw(GLuint modelLoc, GLuint colorLoc, GLuint useTexLoc) const {
        glm::mat4 mat = glm::translate(glm::mat4(1.0f), position);
        mat = glm::rotate(mat, glm::radians(headingAngle - 90.0f), glm::vec3(0, 1, 0));
        for (const auto& p : parts) p.draw(modelLoc, colorLoc, useTexLoc, mat);
    }
};