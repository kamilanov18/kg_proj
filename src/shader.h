#pragma once

#include <glad/glad.h>

#include <string>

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
