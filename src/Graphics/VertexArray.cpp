#include <cstdint>
#include <utility>

#include "GLIM/Graphics/VertexArray.hpp"

using namespace gl;

static void UploadBuffer(unsigned int target, std::size_t& capacity, const void* data, std::size_t size, unsigned int usage) {
    if (size > capacity) {
        glBufferData(target, static_cast<GLsizeiptr>(size), data, usage);
        capacity = size;
    } else if (size > 0u) {
        glBufferSubData(target, 0, static_cast<GLsizeiptr>(size), data);
    }
}

VertexArray::VertexArray(PrimitiveType primitiveType) {
    SetPrimitiveType(primitiveType);
}

VertexArray::~VertexArray() {
    if (m_VBO) glDeleteBuffers(1, &m_VBO);
    if (m_EBO) glDeleteBuffers(1, &m_EBO);
    if (m_InstanceVBO) glDeleteBuffers(1, &m_InstanceVBO);
    if (m_VAO) glDeleteVertexArrays(1, &m_VAO);
}

VertexArray::VertexArray(VertexArray&& other) noexcept
    : m_VAO(std::exchange(other.m_VAO, 0u)), m_VBO(std::exchange(other.m_VBO, 0u)),
    m_EBO(std::exchange(other.m_EBO, 0u)), m_InstanceVBO(std::exchange(other.m_InstanceVBO, 0u)),
    m_Layout(std::move(other.m_Layout)), m_Data(std::move(other.m_Data)),
    m_InstanceLayout(std::move(other.m_InstanceLayout)), m_InstanceData(std::move(other.m_InstanceData)),
    m_Indices(std::move(other.m_Indices)),
    m_Stride(std::exchange(other.m_Stride, 0u)), m_InstanceStride(std::exchange(other.m_InstanceStride, 0u)),
    m_PrimitiveType(other.m_PrimitiveType), m_Usage(other.m_Usage),
    m_VBOCapacity(std::exchange(other.m_VBOCapacity, 0u)), m_InstanceCapacity(std::exchange(other.m_InstanceCapacity, 0u)),
    m_EBOCapacity(std::exchange(other.m_EBOCapacity, 0u)), m_Dirty(other.m_Dirty) {
    other.m_Layout.clear();
    other.m_Data.clear();
    other.m_InstanceLayout.clear();
    other.m_InstanceData.clear();
    other.m_Indices.clear();
}

VertexArray& VertexArray::operator=(VertexArray&& other) noexcept {
    if (this != &other) {
        if (m_VBO) glDeleteBuffers(1, &m_VBO);
        if (m_EBO) glDeleteBuffers(1, &m_EBO);
        if (m_InstanceVBO) glDeleteBuffers(1, &m_InstanceVBO);
        if (m_VAO) glDeleteVertexArrays(1, &m_VAO);

        m_VAO = std::exchange(other.m_VAO, 0u);
        m_VBO = std::exchange(other.m_VBO, 0u);
        m_EBO = std::exchange(other.m_EBO, 0u);
        m_InstanceVBO = std::exchange(other.m_InstanceVBO, 0u);

        m_Layout = std::move(other.m_Layout);
        m_Data = std::move(other.m_Data);
        m_InstanceLayout = std::move(other.m_InstanceLayout);
        m_InstanceData = std::move(other.m_InstanceData);
        m_Indices = std::move(other.m_Indices);

        m_Stride = std::exchange(other.m_Stride, 0u);
        m_InstanceStride = std::exchange(other.m_InstanceStride, 0u);
        m_PrimitiveType = other.m_PrimitiveType;
        m_Usage = other.m_Usage;
        m_VBOCapacity = std::exchange(other.m_VBOCapacity, 0u);
        m_InstanceCapacity = std::exchange(other.m_InstanceCapacity, 0u);
        m_EBOCapacity = std::exchange(other.m_EBOCapacity, 0u);
        m_Dirty = other.m_Dirty;

        other.m_Layout.clear();
        other.m_Data.clear();
        other.m_InstanceLayout.clear();
        other.m_InstanceData.clear();
        other.m_Indices.clear();
    }

    return *this;
}

void VertexArray::SetPrimitiveType(PrimitiveType type) {
    m_PrimitiveType = static_cast<unsigned int>(type);
}

void VertexArray::SetUsage(BufferUsage usage) {
    m_Usage = static_cast<unsigned int>(usage);

    m_VBOCapacity = m_InstanceCapacity = m_EBOCapacity = 0u;
    m_Dirty = true;
}

void VertexArray::Clear() {
    m_Data.clear();
    m_Indices.clear();
    m_Dirty = true;
}

void VertexArray::ClearIndices() {
    m_Indices.clear();
    m_Dirty = true;
}

void VertexArray::ClearInstances() {
    m_InstanceData.clear();
    m_Dirty = true;
}

void VertexArray::applyLayout(const std::vector<Element>& layout, unsigned int stride, unsigned int firstLocation, unsigned int divisor) const {
    for (unsigned int i = 0; i < layout.size(); ++i) {
        const Element& e = layout[i];
        const unsigned int location = firstLocation + i;

        glEnableVertexAttribArray(location);

        if (e.Type == GL_FLOAT || e.Normalized) {
            glVertexAttribPointer(
                location, e.Count, e.Type, e.Normalized, stride, (const void*)(uintptr_t)e.Offset
            );
        } else {
            glVertexAttribIPointer(
                location, e.Count, e.Type, stride, (const void*)(uintptr_t)e.Offset
            );
        }

        glVertexAttribDivisor(location, divisor);
    }
}

void VertexArray::Upload() const {
    assert(m_Stride && "vertex layout must be defined before uploading");
    if (!m_Stride) return;

    assert(m_Data.size() % m_Stride == 0 && "data must match vertex layout");
    assert((m_InstanceStride == 0 || m_InstanceData.size() % m_InstanceStride == 0) && "instance data must match instance layout");

    glBindVertexArray(m_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);

    UploadBuffer(GL_ARRAY_BUFFER, m_VBOCapacity, m_Data.data(), m_Data.size(), m_Usage);

    applyLayout(m_Layout, m_Stride, 0, 0);

    if (m_InstanceStride) {
        if (!m_InstanceVBO) glGenBuffers(1, &m_InstanceVBO);

        glBindBuffer(GL_ARRAY_BUFFER, m_InstanceVBO);
        UploadBuffer(GL_ARRAY_BUFFER, m_InstanceCapacity, m_InstanceData.data(), m_InstanceData.size(), m_Usage);

        applyLayout(m_InstanceLayout, m_InstanceStride, static_cast<unsigned int>(m_Layout.size()), 1);
    }

    if (!m_Indices.empty()) {
        if (!m_EBO) glGenBuffers(1, &m_EBO);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
        UploadBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBOCapacity, m_Indices.data(), m_Indices.size() * sizeof(unsigned int), m_Usage);
    }

    m_Dirty = false;
}

void VertexArray::drawImpl(unsigned int instanceCount) const {
    assert(m_Stride && "vertex layout must be defined before drawing");
    if (!m_Stride) return;

    if (m_Dirty) Upload();

    glBindVertexArray(m_VAO);

    if (!m_Indices.empty()) {
        glDrawElementsInstanced(
            m_PrimitiveType, static_cast<GLsizei>(m_Indices.size()), GL_UNSIGNED_INT, nullptr,
            static_cast<GLsizei>(instanceCount)
        );
    } else {
        glDrawArraysInstanced(
            m_PrimitiveType, 0, static_cast<GLsizei>(GetVertexCount()), static_cast<GLsizei>(instanceCount)
        );
    }
}

void VertexArray::Draw() const {
    drawImpl(1u);
}

void VertexArray::DrawInstanced() const {
    drawImpl(GetInstanceCount());
}

void VertexArray::DrawInstanced(unsigned int instanceCount) const {
    drawImpl(instanceCount);
}

void VertexArray::Draw(const SSBO& buffer) const {
    assert(m_Stride && "vertex layout must be defined before drawing");
    if (!m_Stride) return;

    assert(buffer.GetSize() % m_Stride == 0 && "buffer must match vertex layout");

    glBindVertexArray(m_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, buffer.GetId());

    applyLayout(m_Layout, m_Stride, 0, 0);

    glDrawArrays(m_PrimitiveType, 0, static_cast<GLsizei>(buffer.GetSize() / m_Stride));

    // the attributes read from the buffer now, so the next draw from cpu data has to set them up again
    m_Dirty = true;
}

void VertexArray::DrawEmpty(unsigned int vertexCount, unsigned int instanceCount) const {
    // core opengl needs a vao bound even when there is nothing in it
    if (!m_VAO) glGenVertexArrays(1, &m_VAO);

    glBindVertexArray(m_VAO);
    glDrawArraysInstanced(m_PrimitiveType, 0, static_cast<GLsizei>(vertexCount), static_cast<GLsizei>(instanceCount));
}

unsigned int VertexArray::GetVertexCount() const {
    return m_Stride == 0 ? 0 : static_cast<unsigned int>(m_Data.size() / m_Stride);
}

unsigned int VertexArray::GetIndexCount() const {
    return static_cast<unsigned int>(m_Indices.size());
}

unsigned int VertexArray::GetInstanceCount() const {
    return m_InstanceStride == 0 ? 0 : static_cast<unsigned int>(m_InstanceData.size() / m_InstanceStride);
}
