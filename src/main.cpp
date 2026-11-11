#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdio>
#include <cstdlib>
#include <exception>

#include "shader.h"
#include "../TerrainGenerator.h"
#include "../DependencyContainer.h"

namespace {

constexpr int kWidth = 1280;
constexpr int kHeight = 720;

void onFramebufferResize(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

void onKey(GLFWwindow* window, int key, int, int action, int)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

int run(DependencyContainer& dc)
{
    glfwSetErrorCallback([](int code, const char* msg) {
        std::fprintf(stderr, "GLFW error %d: %s\n", code, msg);
    });

    if (!glfwInit())
        return EXIT_FAILURE;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(kWidth, kHeight, "kg_proj", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync
    glfwSetFramebufferSizeCallback(window, onFramebufferResize);
    glfwSetKeyCallback(window, onKey);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fprintf(stderr, "Failed to initialize OpenGL via glad\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }

    std::printf("OpenGL %s | %s\n",
                reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    glEnable(GL_DEPTH_TEST);

    dc.GetTerrainGenerator().GenerateGrid();
	Shader terrainShader("shaders/terrain.vert", "shaders/terrain.frag");
	terrainShader.use();
	glUniform1i(glGetUniformLocation(terrainShader.id(), "uTexture"), 0);

    GLint lightDirLoc = glGetUniformLocation(terrainShader.id(), "uLightDir");
    glm::vec3 lightDir = glm::normalize(glm::vec3(-0.5f, 0.6f, -0.3f));
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    GLint lightColorLoc = glGetUniformLocation(terrainShader.id(), "uLightColor");
    glm::vec3 lightColor = glm::vec3(1.0f, 1.0f, 1.0f);
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    GLint transformLoc = glGetUniformLocation(terrainShader.id(), "uTransform");
	
	while (!glfwWindowShouldClose(window)) {
		glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int fbW, fbH;
        glfwGetFramebufferSize(window, &fbW, &fbH);

        float aspect = fbH > 0 ? static_cast<float>(fbW) / fbH : 1.0f;
		float centerPoint = dc.GetTerrainGenerator().GetTerrainSize() / 2.0f;

		glm::mat4 projection = glm::perspective(glm::radians(45.f), aspect, 0.1f, 1000.0f);
		glm::mat4 view = glm::lookAt(
            glm::vec3(centerPoint/2,150.0f, centerPoint), 
            glm::vec3(centerPoint, 70.0f, centerPoint), glm::vec3(0.0f, 1.0f, 0.0f)
        );
		
		glm::mat4 transform = projection * view;
		glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transform));

		dc.GetTerrainGenerator().Draw();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	dc.GetTerrainGenerator().Free();
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}

} // namespace

int main()
{
    try {
		DependencyContainer dependencyContainer(std::make_unique<TerrainGenerator>(500, 12345, 1.0f, 150.0f, .4f));       
        return run(dependencyContainer);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Fatal: %s\n", e.what());
        glfwTerminate();
        return EXIT_FAILURE;
    }
}
