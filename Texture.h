#pragma once
#include <string>
#include "stb_image.h"

class Texture
{
public:
	Texture(const std::string& path, bool tile = false) : path(path)
	{
		this->data = stbi_load(path.c_str(), &this->width, &this->height, &this->channels, 4);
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
	}
	const std::string& GetPath() const { return path; }
	const int GetWidth() const { return width; }
	const int GetHeight() const { return height; }
	const int GetChannels() const { return channels; }
	const unsigned char* GetData() const { return data; }
	const GLuint GetID() const { return id; }
	void Free()
	{
		glDeleteTextures(1, &id);
		if(this->data!=nullptr)
			stbi_image_free(data);
	}
private:
	GLuint id;
	int height, width, channels;
	unsigned char* data;
	std::string path;
};