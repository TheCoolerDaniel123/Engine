#include "ShaderProgram.h"

#include <format>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

#include <glm/gtc/type_ptr.hpp>

namespace fs = std::filesystem;

namespace
{
	GLuint Compile(GLenum type, const std::string& code, const char* label)
	{
		const GLuint shader = glCreateShader(type);
		const char* src = code.c_str();
		glShaderSource(shader, 1, &src, nullptr);
		glCompileShader(shader);

		GLint ok = 0;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
		if (!ok)
		{
			char log[1024];
			glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
			glDeleteShader(shader);
			throw std::runtime_error(std::format("{} shader compile error:\n{}", label, log));
		}

		return shader;
	}

	std::string ReadFile(const fs::path& path)
	{
		std::ifstream file(path);
		if (!file)
			throw std::runtime_error("Cannot open shader file: " + path.string());

		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}

	std::string Expand(const fs::path& path, const fs::path& root, std::set<fs::path>& included)
	{
		std::istringstream code(ReadFile(path));
		std::string line, result;

		while (std::getline(code, line))
		{
			if (line.rfind("#include", 0) == 0)
			{
				const auto start = line.find('"');
				const auto end = line.rfind('"');

				//malformed directive is left as is, so the GLSL compiler reports it
				if (start != std::string::npos && end != start)
				{
					const std::string tail = line.substr(end + 1);
					const std::string name = line.substr(start + 1, end - start - 1);
					const fs::path local = (path.parent_path() / name).lexically_normal();
					const fs::path header = fs::exists(local) ? local : (root / name).lexically_normal();

					//each file is inserted once; a repeated include keeps only the line tail
					if (included.insert(header).second)
						result += Expand(header, root, included) + "\n" + tail;
					else
						result += tail;

					result += "\n";
					continue;
				}
			}
			result += line + "\n";
		}
		return result;
	}

	std::string InjectDefines(std::string source, const ShaderDefines& defines)
	{
		if (defines.empty())
			return source;

		std::string block;
		for (const auto& [name, value] : defines)
			block += std::format("#define {} {}\n", name, value);

		const auto version = source.find("#version");
		if (version == std::string::npos)
			return block + source;

		const auto eol = source.find('\n', version);
		if (eol == std::string::npos)
			return source + "\n" + block;

		source.insert(eol + 1, block);
		return source;
	}

	std::string LoadShaderSource(const fs::path& path, const fs::path& root, bool preprocess, const ShaderDefines& defines)
	{
		std::string source;
		if (preprocess)
		{
			std::set<fs::path> included;
			const fs::path normalized = path.lexically_normal();
			included.insert(normalized);
			source = Expand(normalized, root, included);
		}
		else source = ReadFile(path);;

		return InjectDefines(std::move(source), defines);
	}
}

ShaderProgram::ShaderProgram(
	const std::vector<std::filesystem::path>& stages,
	const std::filesystem::path& root,
	bool preprocess,
	const ShaderDefines& defines)
{
	if (stages.size() < 2 || stages.size() > 3)
		throw std::runtime_error("ShaderProgram needs 2 or 3 stage files");

	static constexpr GLenum types[] = { GL_VERTEX_SHADER, GL_FRAGMENT_SHADER, GL_GEOMETRY_SHADER };
	static constexpr const char* labels[] = { "Vertex", "Fragment", "Geometry" };

	id = glCreateProgram();
	std::vector<GLuint> compiled;

	try
	{
		for (std::size_t i = 0; i < stages.size(); ++i)
		{
			compiled.push_back(Compile(types[i], LoadShaderSource(stages[i], root, preprocess, defines), labels[i]));
			glAttachShader(id, compiled.back());
		}

		glLinkProgram(id);

		GLint ok = 0;
		glGetProgramiv(id, GL_LINK_STATUS, &ok);
		if (!ok)
		{
			char log[1024];
			glGetProgramInfoLog(id, sizeof(log), nullptr, log);
			throw std::runtime_error(std::format("Program link error:\n{}", log));
		}
	}
	catch (...)
	{
		for (GLuint s : compiled) glDeleteShader(s);
		glDeleteProgram(id);
		id = 0;
		throw;
	}

	for (GLuint s : compiled) glDeleteShader(s); //already linked into the program
}

ShaderProgram::~ShaderProgram()
{
	glDeleteProgram(id); //id == 0 is silently ignored by OpenGL
}

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
	: id(other.id), locations(std::move(other.locations))
{
	other.id = 0;
}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept
{
	if (this != &other)
	{
		glDeleteProgram(id);
		id = other.id;
		other.id = 0;
		locations = std::move(other.locations);
	}
	return *this;
}

GLint ShaderProgram::Location(std::string_view name) const
{
	if (const auto it = locations.find(name); it != locations.end())
		return it->second;

	//-1 means the uniform doesn't exist or was optimized out: not an error, glUniform* ignores it
	const std::string key(name);
	const GLint loc = glGetUniformLocation(id, key.c_str());
	locations.emplace(key, loc);
	return loc;
}

void ShaderProgram::Set(std::string_view n, bool v) const { glUniform1i(Location(n), v); }
void ShaderProgram::Set(std::string_view n, int v) const { glUniform1i(Location(n), v); }
void ShaderProgram::Set(std::string_view n, float v) const { glUniform1f(Location(n), v); }
void ShaderProgram::Set(std::string_view n, const glm::vec2& v) const { glUniform2fv(Location(n), 1, glm::value_ptr(v)); }
void ShaderProgram::Set(std::string_view n, const glm::vec3& v) const { glUniform3fv(Location(n), 1, glm::value_ptr(v)); }
void ShaderProgram::Set(std::string_view n, const glm::vec4& v) const { glUniform4fv(Location(n), 1, glm::value_ptr(v)); }
void ShaderProgram::Set(std::string_view n, const glm::mat3& v) const { glUniformMatrix3fv(Location(n), 1, GL_FALSE, glm::value_ptr(v)); }
void ShaderProgram::Set(std::string_view n, const glm::mat4& v) const { glUniformMatrix4fv(Location(n), 1, GL_FALSE, glm::value_ptr(v)); }
void ShaderProgram::Set(std::string_view n, std::span<const glm::mat4> v) const
{
	if (v.empty()) return;
	glUniformMatrix4fv(Location(n), static_cast<GLsizei>(v.size()), GL_FALSE, glm::value_ptr(v.front()));
}