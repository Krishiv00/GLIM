#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "GL/glew.h"

namespace gl {
    class SSBO {
    private:
        unsigned int m_Handle{0u};
        unsigned int m_Binding{0u};

        std::size_t m_Size{0u};

    public:
        SSBO() = default;
        SSBO(unsigned int binding) : m_Binding(binding) {}

        ~SSBO() {
            if (m_Handle) glDeleteBuffers(1, &m_Handle);
        }

        SSBO(const SSBO&) = delete;
        SSBO& operator=(const SSBO&) = delete;

        SSBO(SSBO&& other) noexcept : m_Handle(other.m_Handle), m_Binding(other.m_Binding), m_Size(other.m_Size) {
            other.m_Handle = 0u;
            other.m_Size = 0u;
        }

        SSBO& operator=(SSBO&& other) noexcept {
            if (this != &other) {
                if (m_Handle) glDeleteBuffers(1, &m_Handle);

                m_Handle = other.m_Handle;
                m_Binding = other.m_Binding;
                m_Size = other.m_Size;

                other.m_Handle = 0u;
                other.m_Size = 0u;
            }

            return *this;
        }

        void SetBinding(unsigned int binding) {
            m_Binding = binding;
        }

        void Bind() const {
            assert(m_Handle && "ssbo has not been uploaded yet");
            glBindBufferBase(GL_SHADER_STORAGE_BUFFER, m_Binding, m_Handle);
        }

        void Upload(const void* data, std::size_t size) {
            if (!m_Handle) glGenBuffers(1, &m_Handle);

            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_Handle);

            if (data && size && size == m_Size) {
                glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, size, data);
            } else {
                glBufferData(GL_SHADER_STORAGE_BUFFER, size, data, GL_DYNAMIC_DRAW);
            }

            m_Size = size;

            Bind();
        }

        template<typename T>
        void Upload(const std::vector<T>& data) {
            Upload(data.data(), data.size() * sizeof(T));
        }

        void Allocate(std::size_t size) {
            Upload(nullptr, size);

            if (size) glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R8UI, GL_RED_INTEGER, GL_UNSIGNED_BYTE, nullptr);
        }

        void Clear() {
            assert(m_Handle && "ssbo has not been uploaded yet");

            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_Handle);
            glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R8UI, GL_RED_INTEGER, GL_UNSIGNED_BYTE, nullptr);
        }

        void Update(const void* data, std::size_t size, std::size_t offset = 0u) {
            assert(m_Handle && "ssbo has not been uploaded yet");
            assert(offset + size <= m_Size && "update is out of the buffer bounds");

            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_Handle);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, offset, size, data);
        }

        void Download(void* data, std::size_t size, std::size_t offset = 0u) const {
            assert(m_Handle && "ssbo has not been uploaded yet");
            assert(offset + size <= m_Size && "download is out of the buffer bounds");

            glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);

            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_Handle);
            glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, offset, size, data);
        }

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }

        [[nodiscard]]
        inline unsigned int GetBinding() const noexcept {
            return m_Binding;
        }

        [[nodiscard]]
        inline std::size_t GetSize() const noexcept {
            return m_Size;
        }
    };
}
