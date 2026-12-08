#pragma once
#include "Mesh.hpp"
#include <fstream>
#include <sstream>

class ObjLoader {
public:
    static std::vector<Mesh> load(const std::string& filepath) {
        std::vector<Mesh> meshes;
        std::vector<glm::vec3> pos, norm;
        std::vector<glm::vec2> uv;
        std::string name = "Bryla_0", line;
        std::vector<Vertex> verts;

        std::ifstream file(filepath);
        if (!file.is_open()) return meshes;

        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string prefix;
            iss >> prefix;

            if (prefix == "o" || prefix == "g") {
                if (!verts.empty()) {
                    meshes.emplace_back(name, std::move(verts));
                    verts.clear();
                }
                std::getline(iss >> std::ws, name);
            }
            else if (prefix == "v") {
                glm::vec3 p; iss >> p.x >> p.y >> p.z; pos.push_back(p);
            }
            else if (prefix == "vn") {
                glm::vec3 n; iss >> n.x >> n.y >> n.z; norm.push_back(n);
            }
            else if (prefix == "vt") {
                glm::vec2 t; iss >> t.x >> t.y; uv.push_back(t);
            }
            else if (prefix == "f") {
                std::vector<Vertex> face;
                std::string tok;
                while (iss >> tok) face.push_back(parseVertex(tok, pos, norm, uv));
                for (size_t i = 1; i + 1 < face.size(); ++i) {
                    verts.push_back(face[0]);
                    verts.push_back(face[i]);
                    verts.push_back(face[i + 1]);
                }
            }
        }
        if (!verts.empty()) meshes.emplace_back(name, std::move(verts));
        return meshes;
    }

private:
    static Vertex parseVertex(const std::string& tok, const std::vector<glm::vec3>& pos,
        const std::vector<glm::vec3>& norm, const std::vector<glm::vec2>& uv) {
        Vertex v{};
        std::stringstream ss(tok);
        std::string s;
        int idx[3] = { 0, 0, 0 }, i = 0;
        while (std::getline(ss, s, '/') && i < 3) {
            if (!s.empty()) idx[i] = std::stoi(s);
            i++;
        }
        if (idx[0] > 0) v.position = pos[idx[0] - 1];
        v.texCoords = (idx[1] > 0) ? uv[idx[1] - 1] : glm::vec2(v.position.x * 0.3f, v.position.z * 0.3f);
        if (idx[2] > 0) v.normal = norm[idx[2] - 1];
        return v;
    }
};