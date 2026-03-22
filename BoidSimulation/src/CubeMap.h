#pragma once

#include <vector>
#include <string>

#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"

class CubeMap {
private:
	unsigned int m_rendererId;

	VertexArray m_va;
	VertexBuffer m_vb;

public:
	CubeMap();

	void initialize(const std::vector<std::string>& faces);
	void bind() const;
};

