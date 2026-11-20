#pragma once

#include "Mesh.h"

namespace Primitives
{
	Mesh Quad(float size = 1.f); //Quad in the XY plane centered at the origin, with UVs. Indexed (2 triangles).
	Mesh SkyboxCube(); //8 vertices, positions only, viewed from inside
	Mesh Box(const glm::vec3& halfExtents = glm::vec3(0.5f)); //lit box: 24 vertices with normals, UVs and tangents
}
