#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Boid {
public:
	const glm::mat4& getModelMatrix() const;
};

