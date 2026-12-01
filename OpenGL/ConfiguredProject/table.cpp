#include "Table.h"

Table::Table(const std::string& modelPath, const std::string& texturePath)
    : m_position(0.0f),
    m_rotation(0.0f),
    m_model(modelPath),
    m_texture(texturePath, "diffuse")
{}

Table::~Table()
{}