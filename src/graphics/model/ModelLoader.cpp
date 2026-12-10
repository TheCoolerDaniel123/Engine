#include "ModelLoader.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <stdexcept>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include "core/Log.h"
#include "core/Aabb.h"
#include "graphics/texture/TextureLibrary.h"
#include "AssimpConvert.h"

namespace
{
	namespace fs = std::filesystem;
	namespace attr = VertexAttr;

	struct Loader
	{
		const fs::path directory;
		const bool isObj;
		const bool skinned;
		TextureLibrary& textures;

		Model& out;
		BoneMap bones;
		std::vector<glm::mat4> bindPose; //indexed by bone id, grows together with bones

		std::unordered_map<std::string, glm::mat4> nodeGlobals; //bind pose of the file's own hierarchy
		Aabb skinnedBounds; //weighted vertices, skinned in that pose

		void ProcessNode(const aiNode* node, const aiScene* scene)
		{
			for (unsigned i = 0; i < node->mNumMeshes; ++i)
				AddMesh(scene->mMeshes[node->mMeshes[i]], scene);
			for (unsigned i = 0; i < node->mNumChildren; ++i)
				ProcessNode(node->mChildren[i], scene);
		}

		void AddMesh(const aiMesh* ai, const aiScene* scene)
		{
			const bool hasNormals = ai->HasNormals();
			const bool hasUv = ai->HasTextureCoords(0);
			const bool hasTangents = hasUv && ai->HasTangentsAndBitangents();
			const bool hasBones = skinned; //one rigid mesh in a skinned model needs the bone attributes too

			attr::Mask mask = attr::Position;
			if (hasNormals)  mask |= attr::Normal;
			if (hasUv)       mask |= attr::TexCoords;
			if (hasTangents) mask |= attr::Tangents;
			if (hasBones)    mask |= attr::Bones;

			std::vector<Vertex> vertices(ai->mNumVertices);
			for (unsigned i = 0; i < ai->mNumVertices; ++i)
			{
				Vertex& v = vertices[i];
				v.position = assimp_convert::ToGlm(ai->mVertices[i]);
				if (hasNormals) v.normal = assimp_convert::ToGlm(ai->mNormals[i]);
				if (hasUv)      v.uv = { ai->mTextureCoords[0][i].x, ai->mTextureCoords[0][i].y };
				if (hasTangents)
				{
					v.tangent = assimp_convert::ToGlm(ai->mTangents[i]);
					v.bitangent = assimp_convert::ToGlm(ai->mBitangents[i]);
				}
			}

			std::vector<unsigned> indices;
			indices.reserve(static_cast<std::size_t>(ai->mNumFaces) * 3);
			for (unsigned f = 0; f < ai->mNumFaces; ++f)
			{
				const aiFace& face = ai->mFaces[f];
				if (face.mNumIndices != 3) continue; //points and lines are not drawn as triangles
				indices.insert(indices.end(), face.mIndices, face.mIndices + 3);
			}

			if (indices.empty())
			{
				Log::Message(std::format("Mesh '{}' has no triangles, skipped", ai->mName.C_Str()), Log::LOG_WARNING);
				return;
			}

			if (ai->HasBones())
			{
				ExtractBones(vertices, ai);
				ExtendSkinnedBounds(vertices, ai);
			}

			Material material;
			if (ai->mMaterialIndex < scene->mNumMaterials)
			{
				const aiMaterial* m = scene->mMaterials[ai->mMaterialIndex];
				AddTextures(material, m, aiTextureType_DIFFUSE, TextureRole::Diffuse);
				AddTextures(material, m, aiTextureType_SPECULAR, TextureRole::Specular);
				//OBJ exporters put bump/normal maps into the HEIGHT slot
				AddTextures(material, m, isObj ? aiTextureType_HEIGHT : aiTextureType_NORMALS, TextureRole::Normal);
				AddTextures(material, m, aiTextureType_AMBIENT, TextureRole::Height);
			}

			out.AddPart(Mesh(vertices, indices, mask), std::move(material));
		}

		void AddTextures(Material& material, const aiMaterial* ai, aiTextureType type, TextureRole role)
		{
			for (unsigned i = 0; i < ai->GetTextureCount(type); ++i)
			{
				aiString name;
				if (ai->GetTexture(type, i, &name) != AI_SUCCESS)
					continue;

				if (name.C_Str()[0] == '*') //embedded texture ("*0"), not supported yet
				{
					Log::Message("Embedded textures are not supported, skipped", Log::LOG_WARNING);
					continue;
				}

				//absolute path: TextureLibrary prepends its root only to relative paths
				const fs::path path = fs::absolute(directory / fs::path(name.C_Str()));

				try
				{
					//UVs are flipped by Assimp (aiProcess_FlipUVs), so images are loaded unflipped.
					//TODO: srgb = true for diffuse maps once gamma correction is introduced.
					material.AddTexture(role, textures.Load2D(path, { .flipVertically = false, .srgb = false }));
				}
				catch (const std::exception& e)
				{
					Log::Message(std::format("Texture skipped: {}", e.what()), Log::LOG_WARNING);
				}
			}
		}

		void ExtractBones(std::vector<Vertex>& vertices, const aiMesh* ai)
		{
			for (unsigned b = 0; b < ai->mNumBones; ++b)
			{
				const aiBone* bone = ai->mBones[b];

				const auto [it, inserted] = bones.try_emplace(
					bone->mName.C_Str(),
					BoneInfo{ static_cast<int>(bones.size()), assimp_convert::ToGlm(bone->mOffsetMatrix) });
				const int id = it->second.id;

				if (inserted)
				{
					const auto node = nodeGlobals.find(bone->mName.C_Str());
					if (node == nodeGlobals.end())
						throw std::runtime_error(std::format("Bone '{}' has no node in the hierarchy", bone->mName.C_Str()));
					bindPose.push_back(node->second * it->second.offset); //the id equals the index
				}

				for (unsigned w = 0; w < bone->mNumWeights; ++w)
				{
					const aiVertexWeight& vw = bone->mWeights[w];
					if (vw.mVertexId >= vertices.size())
						throw std::runtime_error(std::format("Bone '{}' references a missing vertex", bone->mName.C_Str()));
					vertices[vw.mVertexId].AddBone(id, vw.mWeight);
				}
			}
		}

		void CollectNodeGlobals(const aiNode* node, const glm::mat4& parent)
		{
			const glm::mat4 global = parent * assimp_convert::ToGlm(node->mTransformation);
			nodeGlobals[node->mName.C_Str()] = global;
			for (unsigned i = 0; i < node->mNumChildren; ++i)
				CollectNodeGlobals(node->mChildren[i], global);
		}

		//Must run after ExtractBones (it validated the vertex ids). Unweighted vertices are skipped.
		void ExtendSkinnedBounds(const std::vector<Vertex>& vertices, const aiMesh* ai)
		{
			std::vector<glm::vec3> sum(vertices.size(), glm::vec3(0.f));
			std::vector<float> total(vertices.size(), 0.f);

			for (unsigned b = 0; b < ai->mNumBones; ++b)
			{
				const aiBone* bone = ai->mBones[b];
				const auto node = nodeGlobals.find(bone->mName.C_Str());
				if (node == nodeGlobals.end()) continue;

				const glm::mat4 skin = node->second * assimp_convert::ToGlm(bone->mOffsetMatrix);
				for (unsigned w = 0; w < bone->mNumWeights; ++w)
				{
					const aiVertexWeight& vw = bone->mWeights[w];
					sum[vw.mVertexId] += vw.mWeight * glm::vec3(skin * glm::vec4(vertices[vw.mVertexId].position, 1.f));
					total[vw.mVertexId] += vw.mWeight;
				}
			}

			for (std::size_t i = 0; i < vertices.size(); ++i)
				if (total[i] > 0.f)
					skinnedBounds.Extend(sum[i] / total[i]);
		}

		//Parents and joint positions of the bones, from the file's own hierarchy in the bind pose.
		//Must run after ProcessNode (the bones are known) and before the bones are moved out.
		void AssignBoneHierarchy(const aiNode* node, int parentBone)
		{
			int current = parentBone;
			const auto it = bones.find(node->mName.C_Str());
			if (it != bones.end())
			{
				it->second.parent = parentBone;
				it->second.bindPosition = glm::vec3(nodeGlobals.at(node->mName.C_Str())[3]);
				current = it->second.id;
			}
			for (unsigned i = 0; i < node->mNumChildren; ++i)
				AssignBoneHierarchy(node->mChildren[i], current);
		}
	};
}

Model LoadModel(const fs::path& path, TextureLibrary& textures)
{
	Assimp::Importer importer;
	const aiScene* scene = importer.ReadFile(
		path.string().c_str(),
		aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs |
		aiProcess_CalcTangentSpace | aiProcess_LimitBoneWeights); //limit = 4 influences, as in the vertex layout

	if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
		throw std::runtime_error(std::format("Failed to load model '{}': {}", path.string(), importer.GetErrorString()));

	std::string ext = path.extension().string();
	std::ranges::transform(ext, ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

	Model result;

	bool skinned = false;
	for (unsigned i = 0; i < scene->mNumMeshes; ++i)
		skinned = skinned || scene->mMeshes[i]->HasBones();

	Loader loader{ path.parent_path(), ext == ".obj", skinned, textures, result };

	if (skinned)
		loader.CollectNodeGlobals(scene->mRootNode, glm::mat4(1.f));
	
	loader.ProcessNode(scene->mRootNode, scene);

	if (skinned)
		loader.AssignBoneHierarchy(scene->mRootNode, -1);

	result.SetBones(std::move(loader.bones));
	result.SetBindPose(std::move(loader.bindPose));

	if (!loader.skinnedBounds.IsEmpty())
		result.SetBounds(loader.skinnedBounds);

	if (result.IsSkinned())
		result.SetSpecular(glm::vec3(0.01f), 64.f); //applied to the whole model

	result.Validate();

	return result;
} 