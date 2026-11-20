#include "DepthViewer.h"

#include "graphics/lighting/DepthTarget.h"
#include "graphics/shader/ShaderProgram.h"
#include "graphics/shader/ShaderNames.h"

namespace
{
	//Keeps the state of the frame: the overlay must not leave depth testing disabled.
	class DepthTestOff
	{
		public:
			DepthTestOff() : wasOn(glIsEnabled(GL_DEPTH_TEST)) { glDisable(GL_DEPTH_TEST); }
			~DepthTestOff() { if (wasOn) glEnable(GL_DEPTH_TEST); }
		private:
			GLboolean wasOn;
	};

	namespace sn = ShaderNames::Debug::DepthMaps;
}

DepthViewer::DepthViewer(ShaderProgram& planarShader, ShaderProgram& cubeShader): planar(planarShader), cube(cubeShader)
{
	glGenVertexArrays(1, &vao);
}

DepthViewer::~DepthViewer() { glDeleteVertexArrays(1, &vao); }

void DepthViewer::ShowPlanar(const DepthTarget& map, bool perspective, float nearPlane, float farPlane, const glm::vec4& rect)
{
	const DepthTestOff guard;

	planar.Use();
	planar.Set(sn::DrawingRect, rect);
	planar.Set(sn::IsPersective, perspective);
	planar.Set(sn::PerspectiveNearPlane, nearPlane);
	planar.Set(sn::PerspectiveFarPlane, farPlane);
	planar.Set(sn::DepthMap, 0);
	map.BindTexture(0);

	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
}

void DepthViewer::ShowCube(const DepthTarget& map, const glm::vec4& rect)
{
	const DepthTestOff guard;

	//column and row of every face in the cross (row 0 is the bottom): +X -X +Y -Y +Z -Z
	static constexpr int cells[6][2] = { { 2, 1 }, { 0, 1 }, { 1, 2 }, { 1, 0 }, { 1, 1 }, { 3, 1 } };
	const float w = (rect.z - rect.x) / 4.f;
	const float h = (rect.w - rect.y) / 3.f;

	cube.Use();
	cube.Set(sn::DepthMap, 0);
	map.BindTexture(0);
	glBindVertexArray(vao);

	for (int face = 0; face < 6; ++face)
	{
		const float x = rect.x + cells[face][0] * w;
		const float y = rect.y + cells[face][1] * h;
		cube.Set(sn::DrawingRect, glm::vec4(x, y, x + w, y + h));
		cube.Set(sn::CubeFace, face);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	}
	glBindVertexArray(0);
}