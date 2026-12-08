#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <string>
#include <algorithm>
#include <fstream>
#include <iostream>

struct Vertex {
    glm::vec3 position{ 0.0f };
    glm::vec3 normal{ 0.0f, 1.0f, 0.0f };
    glm::vec2 texCoords{ 0.0f };
};

inline GLuint loadBMP(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return 0;

    unsigned char header[54];
    file.read(reinterpret_cast<char*>(header), 54);
    int dataPos = *reinterpret_cast<int*>(&header[10]);
    int width = *reinterpret_cast<int*>(&header[18]);
    int height = *reinterpret_cast<int*>(&header[22]);
    if (dataPos == 0) dataPos = 54;

    int rowSize = (width * 3 + 3) & ~3;
    std::vector<unsigned char> data(rowSize * height);
    file.seekg(dataPos);
    file.read(reinterpret_cast<char*>(data.data()), data.size());

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    return texID;
}

class Mesh {
public:
    std::string name;
    std::vector<Vertex> vertices;
    glm::vec3 pivot{ 0.0f };
    glm::vec3 localRotation{ 0.0f };
    glm::vec3 color{ 0.75f, 0.78f, 0.80f };
    GLuint texture = 0;

    Mesh(const std::string& meshName, std::vector<Vertex> verts)
        : name(meshName), vertices(std::move(verts)) {
        if (vertices.empty()) return;

        glm::vec3 minB = vertices[0].position, maxB = vertices[0].position;
        for (const auto& v : vertices) {
            minB = glm::min(minB, v.position);
            maxB = glm::max(maxB, v.position);
        }
        pivot = (minB + maxB) * 0.5f;
        for (auto& v : vertices) v.position -= pivot;

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoords));
        glBindVertexArray(0);
    }

    void draw(GLuint modelLoc, GLuint colorLoc, GLuint useTexLoc, const glm::mat4& parent) const {
        if (vertices.empty()) return;

        glm::mat4 model = glm::translate(parent, pivot);
        model = glm::rotate(model, glm::radians(localRotation.y), glm::vec3(0, 1, 0));
        model = glm::rotate(model, glm::radians(localRotation.z), glm::vec3(0, 0, 1));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
        glUniform3fv(colorLoc, 1, &color[0]);
        glUniform1i(useTexLoc, texture != 0 ? 1 : 0);
        if (texture != 0) glBindTexture(GL_TEXTURE_2D, texture);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
    }

private:
    GLuint VAO = 0, VBO = 0;
};