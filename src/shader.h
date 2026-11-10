#pragma once

#include <glad/glad.h>

#include <string>

// Compiles and links a vertex + fragment shader pair loaded from disk.
// Paths are relative to the working directory (e.g. "shaders/basic.vert").
// Throws std::runtime_error with the GL info log if anything fails.
class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const { glUseProgram(m_program); }
    GLuint id() const { return m_program; }

private:
    GLuint m_program = 0;
};
