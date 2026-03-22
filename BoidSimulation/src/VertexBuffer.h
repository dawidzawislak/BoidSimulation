#pragma once

class VertexBuffer {
private:
	unsigned int m_rendererID;

public:
	VertexBuffer(const void* data, unsigned int size);
	VertexBuffer();
	~VertexBuffer();

	void initialize(const void* data, unsigned int size);

	void bind() const;
	void unbind() const;
};

