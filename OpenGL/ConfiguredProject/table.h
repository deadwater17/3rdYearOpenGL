#include "shader.h"
#include "model.h"
#include "texture.h"

class Table
{
public:
	Table(const std::string& modelPath, const std::string& texturePath);
	~Table();

private:
	glm::vec3 m_position;
	glm::vec3 m_rotation;
	Model m_model;
	Texture m_texture;
};