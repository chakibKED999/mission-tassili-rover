#pragma once
#include "Mission.hpp"
#include <glad/glad.h>
#include <filesystem>
#include <cstdint>
namespace tassili {
struct Vertex { vec3 position, normal; vec2 uv; };
struct Geometry {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};
struct Mesh { GLuint vao=0,vbo=0,ebo=0; GLsizei count=0; };
Mesh upload(const Geometry& geometry);
void release(Mesh& mesh);
Geometry readOBJ(const std::filesystem::path& path);
Geometry boxGeometry();
Geometry cylinderGeometry();
Geometry groundGeometry();
Geometry mesaGeometry(int seed);
float terrainHeight(float x,float z);
}
