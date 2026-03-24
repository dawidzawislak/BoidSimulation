#include "Renderer.h"

#include <iostream>

void glClearError() {
    while (glGetError() != GL_NO_ERROR);
}

bool glCheckError(const char* function, const char* file, int line) {
    while (unsigned int error = glGetError()) {
        std::cout << "[OpenGL Error] (" << error << "): " << function << " " << file << ":" << line << std::endl;
        return false;
    }
    return true;
}

void Renderer::clear() {
    GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
}

void Renderer::draw(const VertexArray& va, const IndexBuffer& ib, const Shader& shader) const {
    shader.bind();
    va.bind();
    ib.bind();
    GLCall(glDrawElements(GL_TRIANGLES, ib.getCount(), GL_UNSIGNED_INT, nullptr));
}

void Renderer::drawInstanced(const VertexArray& va, const IndexBuffer& ib, const Shader& shader, unsigned int instanceCount) const {
    shader.bind();
    va.bind();
    ib.bind();
    GLCall(glDrawElementsInstanced(GL_TRIANGLES, ib.getCount(), GL_UNSIGNED_INT, nullptr, instanceCount));
}

void Renderer::drawVA(const VertexArray& va, const Shader& shader, unsigned int count, unsigned int offset) const {
    shader.bind();
    va.bind();
    GLCall(glDrawArrays(GL_TRIANGLES, offset, count));
}

void Renderer::drawCubeMap(const CubeMap& cubeMap, const Shader& shader) const {
    glDepthFunc(GL_LEQUAL);
    shader.bind();
    shader.bind();
    cubeMap.bind();
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glDepthFunc(GL_LESS);
}
