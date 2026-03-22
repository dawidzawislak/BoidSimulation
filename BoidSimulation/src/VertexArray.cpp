#include "VertexArray.h"

#include "Renderer.h"
#include "VertexBufferLayout.h"

VertexArray::VertexArray()
	: m_rendererId(0) {}

VertexArray::~VertexArray() {
	if (m_rendererId != 0) {
		unbind();
		GLCall(glDeleteVertexArrays(1, &m_rendererId));
	}
}

void VertexArray::initialize() {
	GLCall(glGenVertexArrays(1, &m_rendererId));
}

void VertexArray::addBuffer(const VertexBuffer& vb, const VertexBufferLayout& layout) {
	ASSERT(m_rendererId != 0);
	bind();
	vb.bind();
	const auto& elements = layout.getElements();
	unsigned int offset = 0;
	for (int i = 0; i < elements.size(); i++) {
		const auto& element = elements[i];
		GLCall(glEnableVertexAttribArray(i));
		GLCall(glVertexAttribPointer(i, element.count, element.type, element.normalized, layout.getStride(), (const void*)offset));
		offset += element.count * VertexBufferElement::getSizeOfType(element.type);
	}
}

void VertexArray::bind() const {
	ASSERT(m_rendererId != 0);
	GLCall(glBindVertexArray(m_rendererId));
}

void VertexArray::unbind() const {
	GLCall(glBindVertexArray(0));
}
