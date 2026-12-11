#pragma once
#include <memory>

#include <glm/glm.hpp>

#include "shader.h"
#include "camera.h"
#include "Mesh.h"


class Light
{
public:
	Light(const glm::vec3& position, const glm::vec4& color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

	Light(const Light&) = delete;
	Light& operator=(const Light&) = delete;

	void setPosition(const glm::vec3& p) { m_position = p; }
	void setColor(const glm::vec4& c) { m_color = c; }

	const glm::vec3& position() const { return m_position; }
	const glm::vec4& color() const { return m_color; }

	void applyTo(Shader& sceneShader) const;

	void draw(Camera& camera);

private:
	glm::vec3 m_position;
	glm::vec4 m_color;
	Shader m_shader;                 
	std::shared_ptr<Mesh> m_mesh;    
};