#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <functional>
#include <vector>
#include <utility>
#include <span>

#include <GL/glew.h>
#include <glm/glm.hpp>

using ShaderDefines = std::vector<std::pair<std::string, std::string>>;

class ShaderProgram
{
	public:
		//vertex + fragment [+ geometry]; throws std::runtime_error on any failure
		explicit ShaderProgram(
			const std::vector<std::filesystem::path>& stages,
			const std::filesystem::path& root,
			bool preprocess = true,
			const ShaderDefines& defines = {});
		~ShaderProgram();

		ShaderProgram(const ShaderProgram&) = delete;
		ShaderProgram& operator=(const ShaderProgram&) = delete;
		ShaderProgram(ShaderProgram&& other) noexcept;
		ShaderProgram& operator=(ShaderProgram&& other) noexcept;

		void Use() const { glUseProgram(id); }

		void Set(std::string_view name, bool v) const;
		void Set(std::string_view name, int v) const;
		void Set(std::string_view name, float v) const;
		void Set(std::string_view name, const glm::vec2& v) const;
		void Set(std::string_view name, const glm::vec3& v) const;
		void Set(std::string_view name, const glm::vec4& v) const;
		void Set(std::string_view name, const glm::mat3& v) const;
		void Set(std::string_view name, const glm::mat4& v) const;
		void Set(std::string_view name, std::span<const glm::mat4> matrices) const;

	private:
		GLint Location(std::string_view name) const;

		GLuint id = 0;

		struct StringHash
		{
			using is_transparent = void;
			std::size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
		};
		mutable std::unordered_map<std::string, GLint, StringHash, std::equal_to<>> locations;
};