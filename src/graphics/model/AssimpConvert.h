#pragma once

#include <assimp/scene.h>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace assimp_convert
{
	inline glm::vec3 ToGlm(const aiVector3D& v) { return { v.x, v.y, v.z }; }
	inline glm::quat ToGlm(const aiQuaternion& q) { return glm::quat(q.w, q.x, q.y, q.z); }

	//Assimp matrices are row-major, GLM's are column-major.
	inline glm::mat4 ToGlm(const aiMatrix4x4& m)
	{
		return glm::mat4(
			m.a1, m.b1, m.c1, m.d1,
			m.a2, m.b2, m.c2, m.d2,
			m.a3, m.b3, m.c3, m.d3,
			m.a4, m.b4, m.c4, m.d4);
	}
}