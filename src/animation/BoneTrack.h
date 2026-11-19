#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct aiNodeAnim;

class BoneTrack
{
	public:
		template <typename T>
		struct Key
		{
			T value;
			float time; //in ticks
		};

		explicit BoneTrack(const aiNodeAnim& channel);

		const std::string& Name() const { return name; }
		glm::mat4 Sample(float timeTicks) const; //translation * rotation * scale

	private:
		std::string name;
		std::vector<Key<glm::vec3>> positions;
		std::vector<Key<glm::quat>> rotations;
		std::vector<Key<glm::vec3>> scales;
};