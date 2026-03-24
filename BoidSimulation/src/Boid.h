#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Boid {
public:
	Boid();
	Boid(const glm::vec3& position, const glm::vec3& velocity);

	const glm::vec3& getPosition() const;
	const glm::vec3& getVelocity() const;

	void setPosition(const glm::vec3& position);
	void setVelocity(const glm::vec3& velocity);

	void integrate(const glm::vec3& acceleration, float dt, float maxSpeed);
	glm::mat4 getModelMatrix() const;

private:
	glm::vec3 m_position;
	glm::vec3 m_velocity;
};

