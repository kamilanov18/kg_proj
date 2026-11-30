#pragma once
#include <stdexcept>
#include <string>
#include <glad/glad.h>
#include "stb_image.h"

class Texture
{
public:
	Texture(const std::string& path, bool tile = false) : path(path)
	{
		this->data = stbi_load(path.c_str(), &this->width, &this->height, &this->channels, 4);
		if (this->data == nullptr)
			throw std::runtime_error("Could not load texture: " + path);
		glGenTextures(1, &this->id);
		glBindTexture(GL_TEXTURE_2D, id);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, GetWidth(), GetHeight(), 0, GL_RGBA, GL_UNSIGNED_BYTE, GetData());
		if (tile)
		{
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		}
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glGenerateMipmap(GL_TEXTURE_2D);
		stbi_image_free(this->data);
		this->data = nullptr; // the GPU has its own copy now; nulling it stops Free() from freeing it again
	}
	const std::string& GetPath() const { return path; }
	int GetWidth() const { return width; }
	int GetHeight() const { return height; }
	int GetChannels() const { return channels; }
	const unsigned char* GetData() const { return data; }
	GLuint GetID() const { return id; }
	void Free()
	{
		glDeleteTextures(1, &id);
		id = 0;
		if(this->data!=nullptr)
			stbi_image_free(data);
		data = nullptr;
	}
private:
	GLuint id;
	int height, width, channels;
	unsigned char* data;
	std::string path;
};