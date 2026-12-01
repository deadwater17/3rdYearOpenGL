#pragma once
#include <glad/glad.h>

#include <iostream>
#include <string>
#include <vector>
#include <exception>

#include <stb_image.h>

struct Texture
{
    Texture(const std::string& _path, const std::string& _type);
    ~Texture();

    void bind() const;
    GLuint getID();

    std::string type;

private:
    std::vector<unsigned char> m_data;
    mutable GLuint m_id;
    int m_width;
    int m_height;
    mutable bool m_dirty;
};
