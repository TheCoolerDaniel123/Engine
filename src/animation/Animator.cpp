#include "Animator.h"

#include <cmath>
#include <format>
#include <span>
#include <stdexcept>

#include "graphics/shader/ShaderNames.h"
#include "graphics/shader/ShaderProgram.h"
#include "core/Log.h"

Animator::Animator(const BoneMap& boneMap) : bones(boneMap), finalMatrices(boneMap.size(), glm::mat4(1.f))
{
	if (bones.size() > kMaxBones)
		throw std::length_error(std::format("Model has {} bones, the shaders support {}", bones.size(), kMaxBones));
}

void Animator::Play(std::shared_ptr<const Animation> next, bool loopAnimation)
{
	animation = std::move(next);
	loop = loopAnimation;
	timeTicks = 0.f;
	finished = false;

	nodes.clear();
	if (animation)
	{
		AddNode(animation->Root(), -1);
		
		std::size_t matched = 0;
		for (const Node& n : nodes)
			if (n.boneId >= 0) ++matched;

		if (matched != bones.size())
			Log::Message(
				std::format("Animation '{}' matches {} of {} bones of the model",
				animation->Name(), matched, bones.size()), Log::LOG_WARNING); 
	}
		
	globals.assign(nodes.size(), glm::mat4(1.f));

	Update(0.f); //the pose at time zero is available immediately
}

void Animator::AddNode(const NodeData& data, int parent)
{
	Node node { parent, data.transform, animation->FindTrack(data.name), -1, glm::mat4(1.f) };

	const auto it = bones.find(data.name);
	if (it != bones.end() && it->second.id >= 0 && static_cast<std::size_t>(it->second.id) < finalMatrices.size())
	{
		node.boneId = it->second.id;
		node.offset = it->second.offset;
	}

	const int index = static_cast<int>(nodes.size());
	nodes.push_back(node);
	for (const NodeData& child : data.children)
		AddNode(child, index);
}

void Animator::Update(float dt)
{
	if (!animation)
		return;

	const float duration = animation->DurationTicks();
	if (!finished)
	{
		timeTicks += animation->TicksPerSecond() * dt;
		if (duration > 0.f)
		{
			if (loop)
				timeTicks = std::fmod(timeTicks, duration);
			else if (timeTicks >= duration)
			{
				timeTicks = duration;
				finished = true;
			}
		}
	}

	for (std::size_t i = 0; i < nodes.size(); ++i)
	{
		const Node& n = nodes[i];
		const glm::mat4 local = n.track ? n.track->Sample(timeTicks) : n.bindLocal;
		globals[i] = (n.parent >= 0 ? globals[n.parent] : glm::mat4(1.f)) * local;

		if (n.boneId >= 0)
			finalMatrices[n.boneId] = globals[i] * n.offset;
	}
}

float Animator::TimeSeconds() const
{
	return animation ? timeTicks / animation->TicksPerSecond() : 0.f;
}

void Animator::Upload(const ShaderProgram& shader) const
{
	shader.Set(ShaderNames::Settings::UseAnimation, true);
	shader.Set(ShaderNames::Matrices::BonesArray, std::span<const glm::mat4>(finalMatrices));
}