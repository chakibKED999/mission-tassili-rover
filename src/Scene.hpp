#pragma once
#include "Geometry.hpp"
namespace tassili {
enum Shape { Box,Cylinder,Chassis,Rock,Ground,MesaA,MesaB,MesaC,ShapeCount };
enum Material { Paint,Sand,Stone,Sandstone,Metal,Rubber,Lamp };
struct Item { Shape shape; mat4 model; vec3 tint; Material material; bool casts; };
std::vector<Item> landscape();
void appendRover(std::vector<Item>& items,const Mission& mission);
}
