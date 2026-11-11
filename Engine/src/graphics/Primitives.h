#pragma once

#include "graphics/Mesh.h"

namespace Primitives
{
	//Quad in the XY plane centered at the origin, with UVs. Indexed (2 triangles).
	Mesh Quad(float size = 1.f);
}
