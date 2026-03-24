#include "Boid.h"

Boid::Boid()
	: m_position(0.0f)
	, m_velocity(1.0f, 0.0f, 0.0f) {
}

Boid::Boid(const glm::vec3& position, const glm::vec3& velocity)
	: m_position(position)
	, m_velocity(velocity) {
}

const glm::vec3& Boid::getPosition() const {
	return m_position;
}

const glm::vec3& Boid::getVelocity() const {
	return m_velocity;
}

void Boid::setPosition(const glm::vec3& position) {
	m_position = position;
}

void Boid::setVelocity(const glm::vec3& velocity) {
	m_velocity = velocity;
}

void Boid::integrate(const glm::vec3& acceleration, float dt, float maxSpeed) {
	m_velocity += acceleration * dt;

	float speedSquared = glm::dot(m_velocity, m_velocity);
	float maxSpeedSquared = maxSpeed * maxSpeed;
	if (speedSquared > maxSpeedSquared) {
		m_velocity = glm::normalize(m_velocity) * maxSpeed;
	}

	m_position += m_velocity * dt;
}

glm::mat4 Boid::getModelMatrix() const {
	glm::vec3 forward = m_velocity;
	if (glm::dot(forward, forward) < 1e-6f) {
		forward = glm::vec3(1.0f, 0.0f, 0.0f);
	}
	forward = glm::normalize(forward);

	glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
	glm::vec3 right = glm::cross(worldUp, forward);
	if (glm::dot(right, right) < 1e-6f) {
		worldUp = glm::vec3(0.0f, 0.0f, 1.0f);
		right = glm::cross(worldUp, forward);
	}
	right = glm::normalize(right);

	glm::vec3 up = glm::normalize(glm::cross(forward, right));

	glm::mat4 model(1.0f);
	model[0] = glm::vec4(forward, 0.0f);
	model[1] = glm::vec4(up, 0.0f);
	model[2] = glm::vec4(right, 0.0f);
	model[3] = glm::vec4(m_position, 1.0f);

	return model;
}
