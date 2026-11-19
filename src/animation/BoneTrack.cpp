#include "BoneTrack.h"

#include <algorithm>

#include <assimp/scene.h>
#include <glm/gtc/matrix_transform.hpp>

#include "graphics/model/AssimpConvert.h"

namespace
{
	//Keys are sorted by time: a binary search finds the segment instead of scanning all of them.
	template <typename T, typename Interpolate>
	T SampleKeys(const std::vector<BoneTrack::Key<T>>& keys, float time, const T& fallback, Interpolate interpolate)
	{
		if (keys.empty())
			return fallback;
		if (keys.size() == 1 || time <= keys.front().time)
			return keys.front().value;
		if (time >= keys.back().time)
			return keys.back().value;

		const auto next = std::upper_bound(keys.begin(), keys.end(), time,
			[](float t, const BoneTrack::Key<T>& key) { return t < key.time; });
		const auto prev = next - 1;

		const float factor = (time - prev->time) / (next->time - prev->time);
		return interpolate(prev->value, next->value, factor);
	}
}

BoneTrack::BoneTrack(const aiNodeAnim& c) : name(c.mNodeName.C_Str())
{
	using assimp_convert::ToGlm;

	positions.reserve(c.mNumPositionKeys);
	for (unsigned i = 0; i < c.mNumPositionKeys; ++i)
		positions.push_back({ ToGlm(c.mPositionKeys[i].mValue), static_cast<float>(c.mPositionKeys[i].mTime) });

	rotations.reserve(c.mNumRotationKeys);
	for (unsigned i = 0; i < c.mNumRotationKeys; ++i)
		rotations.push_back({ ToGlm(c.mRotationKeys[i].mValue), static_cast<float>(c.mRotationKeys[i].mTime) });

	scales.reserve(c.mNumScalingKeys);
	for (unsigned i = 0; i < c.mNumScalingKeys; ++i)
		scales.push_back({ ToGlm(c.mScalingKeys[i].mValue), static_cast<float>(c.mScalingKeys[i].mTime) });
}

glm::mat4 BoneTrack::Sample(float t) const
{
	const auto lerp = [](const glm::vec3& a, const glm::vec3& b, float f) { return glm::mix(a, b, f); };
	const auto slerp = [](const glm::quat& a, const glm::quat& b, float f) { return glm::normalize(glm::slerp(a, b, f)); };
	
	const glm::vec3 position = SampleKeys(positions, t, glm::vec3(0.f), lerp);
	const glm::quat rotation = glm::normalize(SampleKeys(rotations, t, glm::quat(1.f, 0.f, 0.f, 0.f), slerp));
	const glm::vec3 scale = SampleKeys(scales, t, glm::vec3(1.f), lerp);

	return glm::translate(glm::mat4(1.f), position) * glm::mat4_cast(rotation) * glm::scale(glm::mat4(1.f), scale);
}