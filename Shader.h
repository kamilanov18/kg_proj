#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>

class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void Use() const { glUseProgram(id); }
    GLuint GetId() const { return id; }

    // Each overload binds this program first, since glUniform* writes to the currently bound program.
    void SetUniform(const std::string& name, int value) const;
    void SetUniform(const std::string& name, float value) const;
    void SetUniform(const std::string& name, const glm::vec3& value) const;
    void SetUniform(const std::string& name, const glm::mat4& value) const;

private:
    // Returns -1 if the uniform doesn't exist or was optimized out by the driver;
    // glUniform* silently ignores location -1, so that case is harmless.
    GLint Location(const std::string& name) const { return glGetUniformLocation(id, name.c_str()); }

    GLuint id = 0;
    std::string ReadFile(const std::string& path);
    GLuint Compile(GLenum type, const std::string& source, const std::string& name);
};
