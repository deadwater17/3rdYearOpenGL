#include "Texture.h"

Texture::Texture(const std::string& _path, const std::string& _type)
    : type(_type)
    , m_id(0)
    , m_width(0)
    , m_height(0)
    , m_dirty(false)
{
    unsigned char* data = stbi_load(
        _path.c_str(),
        &m_width,
        &m_height,
        NULL,
        4
    );

    if (!data)
    {
        throw std::runtime_error("Failed to load texture: " + _path);
    }

    m_data.assign(data, data + (m_width * m_height * 4));

    stbi_image_free(data);

    m_dirty = true;
}

Texture::~Texture()
{
    if (m_id)
    {
        glDeleteTextures(1, &m_id);
    }
}

GLuint Texture::getID()
{
    bind();
    return m_id;
}

void Texture::bind() const
{
    if (!m_id)
    {
        glGenTextures(1, &m_id);

        if (!m_id)
        {
            throw std::runtime_error("Failed to generate texture");
        }
    }

    glBindTexture(GL_TEXTURE_2D, m_id);

    if (m_dirty)
    {
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA,
            m_width,
            m_height,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            m_data.data()
        );

        glGenerateMipmap(GL_TEXTURE_2D);

        m_dirty = false;
    }
}
