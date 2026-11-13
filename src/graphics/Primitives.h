#pragma once

#include "graphics/Mesh.h"

namespace Primitives
{
	Mesh Quad(float size = 1.f); //Quad in the XY plane centered at the origin, with UVs. Indexed (2 triangles).
	Mesh UnitCube(); //positions only, indexed, outward-facing CCW triangles
}
