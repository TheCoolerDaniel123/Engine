#pragma once

#include <memory>
#include <vector>

#include <glm/glm.hpp>

#include "animation/Animation.h"
#include "graphics/model/Skeleton.h"

class ShaderProgram;

//Playback state of one animated object.
class Animator
{
	public:
		//`bones` is ImportedModel::bones. Throws std::length_error if the model has more than kMaxBones bones.
		explicit Animator(const BoneMap& boneMap);

		void Play(std::shared_ptr<const Animation> next, bool loopAnimation = true);

		//dt in seconds. Pass the scaled delta, so pause and slow motion work without any extra code here.
		void Update(float dt);

		bool Finished() const { return finished; }
		float TimeSeconds() const;
		const std::vector<glm::mat4>& FinalMatrices() const { return finalMatrices; }

		//The shader must be in use. Sets has_anim = true and the bone matrices (one call for the whole array).
		void Upload(const ShaderProgram& shader) const;

	private:
		//The hierarchy is flattened once in Play(): parents always come before their children.
		struct Node
		{
			int parent;
			glm::mat4 bindLocal; //used when the node has no keyframes
			const BoneTrack* track;
			int boneId; //-1: not a skin bone, only passes the transform on
			glm::mat4 offset;
		};

		void AddNode(const NodeData& data, int parent);

		BoneMap bones;
		std::shared_ptr<const Animation> animation;
		std::vector<Node> nodes;
		std::vector<glm::mat4> globals;
		std::vector<glm::mat4> finalMatrices;

		float timeTicks = 0.f;
		bool loop = true;
		bool finished = false;
};