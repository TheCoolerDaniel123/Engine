#pragma once

#include <GL/glew.h>

class ScopedDepthTest
{
	public:
		explicit ScopedDepthTest(bool enable) : previous(glIsEnabled(GL_DEPTH_TEST))
		{
			Apply(enable);
		}
		~ScopedDepthTest() { Apply(previous == GL_TRUE); }

		ScopedDepthTest(const ScopedDepthTest&) = delete;
		ScopedDepthTest& operator=(const ScopedDepthTest&) = delete;

	private:
		static void Apply(bool enable)
		{
			if (enable) glEnable(GL_DEPTH_TEST);
			else glDisable(GL_DEPTH_TEST);
		}

		GLboolean previous;
};