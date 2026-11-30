#include "Shader.h"

#include <glm/gtc/type_ptr.hpp>

void Shader::SetUniform(const std::string& name, int value) const
{
    Use();
    glUniform1i(Location(name), value);
}

void Shader::SetUniform(const std::string& name, float value) const
{
    Use();
    glUniform1f(Location(name), value);
}

void Shader::SetUniform(const std::string& name, const glm::vec3& value) const
{
    Use();
    glUniform3fv(Location(name), 1, glm::value_ptr(value));
}

void Shader::SetUniform(const std::string& name, const glm::mat4& value) const
{
    Use();
    glUniformMatrix4fv(Location(name), 1, GL_FALSE, glm::value_ptr(value));
}

std::string Shader::ReadFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Could not open shader file: " + path);
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

GLuint Shader::Compile(GLenum type, const std::string& source, const std::string& name)
{
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile " + name + ":\n" + log);
    }
    return shader;
}

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
{
    GLuint vs = Compile(GL_VERTEX_SHADER, ReadFile(vertexPath), vertexPath);
    GLuint fs = 0;
    try {
        fs = Compile(GL_FRAGMENT_SHADER, ReadFile(fragmentPath), fragmentPath);
    } catch (...) {
        glDeleteShader(vs);
        throw;
    }

    id = glCreateProgram();
    glAttachShader(id, vs);
    glAttachShader(id, fs);
    glLinkProgram(id);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(id, sizeof(log), nullptr, log);
        glDeleteProgram(id);
        throw std::runtime_error(std::string("Failed to link shader program:\n") + log);
    }
}

Shader::~Shader()
{
    glDeleteProgram(id);
}
