#pragma once

#include "VertexArray.h"
#include "IndexBuffer.h"
#include "Shader.h"
#include "CubeMap.h"

#include <GL/glew.h>

class Renderer {

public:
    void clear();
    void draw(const VertexArray& va, const IndexBuffer& ib, const Shader& shader) const;
    void drawInstanced(const VertexArray& va, const IndexBuffer& ib, const Shader& shader, unsigned int instanceCount) const;
    void drawVA(const VertexArray& va, const Shader& shader, unsigned int count, unsigned int offset = 0) const;

    void drawCubeMap(const CubeMap& cubeMap, const Shader& shader) const;
};

#define ASSERT(x) if(!(x)) __debugbreak();
#define GLCall(x) glClearError();\
    x;\
    ASSERT(glCheckError(#x, __FILE__, __LINE__))

void glClearError();

bool glCheckError(const char* function, const char* file, int line);