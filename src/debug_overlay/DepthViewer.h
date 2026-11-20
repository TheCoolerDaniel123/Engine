#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>

class DepthTarget;
class ShaderProgram;

//Draws shadow maps as grayscale pictures on top of the frame. Rectangles are in NDC: (x0, y0, x1, y1).
class DepthViewer
{
	public:
		DepthViewer(ShaderProgram& planarShader, ShaderProgram& cubeShader);
		~DepthViewer();

		DepthViewer(const DepthViewer&) = delete;
		DepthViewer& operator=(const DepthViewer&) = delete;

		//`perspective` linearizes the depth with the given planes (spot lights); the sun's depth is already linear.
		void ShowPlanar(const DepthTarget& map, bool perspective, float nearPlane, float farPlane, const glm::vec4& rect);

		//Six faces as a 4 x 3 cross; the values are distance / far, already linear.
		void ShowCube(const DepthTarget& map, const glm::vec4& rect);

	private:
		ShaderProgram& planar;
		ShaderProgram& cube;
		GLuint vao = 0; //core profile needs a bound VAO even when there are no attributes
};