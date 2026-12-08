#pragma comment(lib, "opengl32.lib")
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include "Rover.hpp"

const char* vsSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
uniform mat4 model, view, projection;
out vec3 Normal;
out vec2 TexCoord;
void main() {
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
})";

const char* fsSrc = R"(
#version 330 core
in vec3 Normal;
in vec2 TexCoord;
uniform vec3 objectColor;
uniform sampler2D ourTexture;
uniform bool useTexture;
out vec4 FragColor;
void main() {
    float diff = max(dot(normalize(Normal), normalize(vec3(0.5, 1.0, 0.4))), 0.25);
    vec3 col = useTexture ? texture(ourTexture, TexCoord).rgb : objectColor;
    FragColor = vec4(diff * col, 1.0);
})";

GLuint createCheckerTex(unsigned char r1, unsigned char g1, unsigned char b1,
    unsigned char r2, unsigned char g2, unsigned char b2) {
    unsigned char pixels[] = {
        r1, g1, b1,   r2, g2, b2,
        r2, g2, b2,   r1, g1, b1
    };
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    return texID;
}

void zaladujElementOtoczenia(std::vector<Mesh>& cel, const std::string& sciezka,
    GLuint tekstura, const glm::vec3& kolor, bool usunDuplikaty = false) {
    std::vector<Mesh> wczytane = ObjLoader::load(sciezka);
    if (wczytane.empty()) {
        std::cerr << "Uwaga: nie udalo sie wczytac pliku " << sciezka << std::endl;
        return;
    }

    for (auto& mesh : wczytane) {
        if (usunDuplikaty) {
            bool duplikat = false;
            for (const auto& istniejacy : cel) {
                if (glm::distance(mesh.pivot, istniejacy.pivot) < 0.05f) {
                    duplikat = true;
                    break;
                }
            }
            if (duplikat) continue;
        }

        mesh.texture = tekstura;
        mesh.color = kolor;
        cel.push_back(std::move(mesh));
    }
}

// Wylicza wysokość Y siatki terenu dla zadanych współrzędnych (x, z)
float wysokoscTerenu(const std::vector<Mesh>& teren, float x, float z, float domyslnaY) {
    float najwyzszeY = -1e9f;
    bool znaleziono = false;

    for (const auto& mesh : teren) {
        for (size_t i = 0; i + 2 < mesh.vertices.size(); i += 3) {
            glm::vec3 a = mesh.pivot + mesh.vertices[i].position;
            glm::vec3 b = mesh.pivot + mesh.vertices[i + 1].position;
            glm::vec3 c = mesh.pivot + mesh.vertices[i + 2].position;

            float minX = std::min({ a.x, b.x, c.x });
            float maxX = std::max({ a.x, b.x, c.x });
            float minZ = std::min({ a.z, b.z, c.z });
            float maxZ = std::max({ a.z, b.z, c.z });
            if (x < minX || x > maxX || z < minZ || z > maxZ) continue;

            float det = (b.z - c.z) * (a.x - c.x) + (c.x - b.x) * (a.z - c.z);
            if (std::abs(det) < 1e-6f) continue;

            float u = ((b.z - c.z) * (x - c.x) + (c.x - b.x) * (z - c.z)) / det;
            float v = ((c.z - a.z) * (x - c.x) + (a.x - c.x) * (z - c.z)) / det;
            float w = 1.0f - u - v;

            const float eps = -1e-4f;
            if (u >= eps && v >= eps && w >= eps) {
                float y = u * a.y + v * b.y + w * c.y;
                if (!znaleziono || y > najwyzszeY) {
                    najwyzszeY = y;
                    znaleziono = true;
                }
            }
        }
    }

    return znaleziono ? najwyzszeY : domyslnaY;
}

int main() {
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Lazik Rolniczy", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glewInit();
    glEnable(GL_DEPTH_TEST);

    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vsSrc, nullptr);
    glCompileShader(vs);
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fsSrc, nullptr);
    glCompileShader(fs);
    GLuint shader = glCreateProgram();
    glAttachShader(shader, vs);
    glAttachShader(shader, fs);
    glLinkProgram(shader);

    GLuint modelLoc = glGetUniformLocation(shader, "model");
    GLuint viewLoc = glGetUniformLocation(shader, "view");
    GLuint projLoc = glGetUniformLocation(shader, "projection");
    GLuint colorLoc = glGetUniformLocation(shader, "objectColor");
    GLuint useTexLoc = glGetUniformLocation(shader, "useTexture");

    // Tekstury
    GLuint texPodloze = createCheckerTex(70, 105, 60, 90, 125, 80);    // Zielona trawa
    GLuint texBrama = createCheckerTex(145, 95, 60, 165, 115, 75);   // Drewniana brama
    GLuint texPnie = createCheckerTex(95, 60, 35, 115, 75, 45);     // Ciemnobrązowa kora
    GLuint texKorony = createCheckerTex(35, 80, 40, 50, 100, 55);     // Ciemnozielone igliwie
    GLuint texLazik = createCheckerTex(195, 155, 50, 165, 125, 40);  // Złoto-żółty korpus
    GLuint texOpona = createCheckerTex(35, 35, 40, 70, 70, 75);      // Bieżnik opon

    // Osobny kontener na teren (do sprawdzania wysokości) oraz pozostałe obiekty
    std::vector<Mesh> teren;
    zaladujElementOtoczenia(teren, "teren.obj", texPodloze, glm::vec3(0.32f, 0.42f, 0.28f));

    std::vector<Mesh> obiektyOtoczenia;
    zaladujElementOtoczenia(obiektyOtoczenia, "brama.obj", texBrama, glm::vec3(0.60f, 0.40f, 0.25f));
    zaladujElementOtoczenia(obiektyOtoczenia, "pnie.obj", texPnie, glm::vec3(0.42f, 0.26f, 0.15f), true);
    zaladujElementOtoczenia(obiektyOtoczenia, "korony.obj", texKorony, glm::vec3(0.16f, 0.35f, 0.18f));

    // Łazik z Blendera + ustawienie startowe na powierzchni terenu
    Rover rover("lazik.obj");
    rover.setTextures(texLazik, texOpona);

    float offsetKol = rover.position.y; // odległość od środka łazika do spodu kół
    rover.position.y = wysokoscTerenu(teren, rover.position.x, rover.position.z, 0.0f) + offsetKol;

    float lastTime = (float)glfwGetTime();
    float camYaw = 0.0f, camDist = 8.5f;

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt = now - lastTime;
        lastTime = now;

        // Sterowanie łazikiem (W, S, A, D)
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) rover.move(4.0f * dt);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) rover.move(-4.0f * dt);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { rover.headingAngle += 90.0f * dt; camYaw += 90.0f * dt; }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) { rover.headingAngle -= 90.0f * dt; camYaw -= 90.0f * dt; }

        // Dopasowanie wysokości łazika do nierówności terenu
        float aktualnyGruntY = rover.position.y - offsetKol;
        float nowyGruntY = wysokoscTerenu(teren, rover.position.x, rover.position.z, aktualnyGruntY);
        rover.position.y = nowyGruntY + offsetKol;

        // Sterowanie kamerą (Strzałki: obrót wokół łazika i przybliżanie)
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) camYaw += 90.0f * dt;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) camYaw -= 90.0f * dt;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) camDist = std::max(4.0f, camDist - 6.0f * dt);
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) camDist = std::min(25.0f, camDist + 6.0f * dt);

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

        glClearColor(0.55f, 0.72f, 0.88f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shader);

        float rad = glm::radians(camYaw);
        glm::vec3 camPos = rover.position + glm::vec3(std::sin(rad) * camDist, 4.5f, std::cos(rad) * camDist);
        float minCamY = wysokoscTerenu(teren, camPos.x, camPos.z, camPos.y - 1.5f) + 1.5f;
        if (camPos.y < minCamY) camPos.y = minCamY;

        glm::mat4 view = glm::lookAt(camPos, rover.position + glm::vec3(0.0f, 0.8f, 0.0f), glm::vec3(0, 1, 0));
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), 1280.0f / 720.0f, 0.1f, 1000.0f);

        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, &proj[0][0]);

        for (const auto& t : teren) t.draw(modelLoc, colorLoc, useTexLoc, glm::mat4(1.0f));
        for (const auto& obj : obiektyOtoczenia) obj.draw(modelLoc, colorLoc, useTexLoc, glm::mat4(1.0f));
        rover.draw(modelLoc, colorLoc, useTexLoc);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}