#pragma once

#include <string>
#include <unordered_map>

#include <glm/glm.hpp>

struct ShaderProgramSource {
	std::string vertexSource;
	std::string fragmentSource;
};

class Shader {
private:
	unsigned int m_rendererId;
	std::string m_filepath;
	std::unordered_map<std::string, int> m_uniformLocationCache;

public:
	Shader();
	~Shader();

	void initialize(const std::string& filepath);

	void bind() const;
	void unbind() const;

	void setUniform4f(const std::string& name, float v0, float v1, float v2, float v3);
	void setUniform3f(const std::string& name, float v0, float v1, float v2);
	void setUniformMat4f(const std::string& name, const glm::mat4& matrix);

private:
	unsigned int compileShader(const std::string& source, unsigned int type);
	unsigned int createShader(const std::string& vertexShader, const std::string& fragmentShader);
	ShaderProgramSource parseShader();
	int getUniformLocation(const std::string& name);
};
