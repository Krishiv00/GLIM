#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

#include "GL/glew.h"

#include "GLIM/Graphics/TypeTraits.hpp"
#include "GLIM/Graphics/SSBO.hpp"

namespace gl {
    class VertexArray final {
    private:
        struct Element {
            unsigned int Count;
            unsigned int Type;
            unsigned int Offset;
            bool Normalized;
        };

        void applyLayout(const std::vector<Element>& layout, unsigned int stride, unsigned int firstLocation, unsigned int divisor) const;

        void drawImpl(unsigned int instanceCount) const;

        mutable unsigned int m_VAO{0};
        unsigned int m_VBO{0};
        mutable unsigned int m_EBO{0};
        mutable unsigned int m_InstanceVBO{0};

        std::vector<Element> m_Layout;
        std::vector<uint8_t> m_Data;

        std::vector<Element> m_InstanceLayout;
        std::vector<uint8_t> m_InstanceData;

        std::vector<unsigned int> m_Indices;

        unsigned int m_Stride{0};
        unsigned int m_InstanceStride{0};

        unsigned int m_PrimitiveType{GL_TRIANGLES};
        unsigned int m_Usage{GL_DYNAMIC_DRAW};

        mutable std::size_t m_VBOCapacity{0u};
        mutable std::size_t m_InstanceCapacity{0u};
        mutable std::size_t m_EBOCapacity{0u};

        mutable bool m_Dirty{true};

    public:
        VertexArray(PrimitiveType primitiveType);

        ~VertexArray();

        VertexArray() = default;
        VertexArray(const VertexArray&) = delete;
        VertexArray& operator=(const VertexArray&) = delete;

        VertexArray(VertexArray&& other) noexcept;
        VertexArray& operator=(VertexArray&& other) noexcept;

        template<typename T>
        void PushLayout(unsigned int count, bool normalized = false) {
            assert(m_InstanceLayout.empty() && "the vertex layout has to be complete before the instance layout");

            if (!m_VAO) glGenVertexArrays(1, &m_VAO);
            if (!m_VBO) glGenBuffers(1, &m_VBO);

            m_Layout.push_back({
                .Count = count,
                .Type = TypeTraits<T>::Type,
                .Offset = m_Stride,
                .Normalized = normalized
            });

            m_Stride += count * sizeof(T);
        }

        template<typename... Args>
        void Append(Args... args) {
            static_assert((std::is_trivially_copyable_v<Args> && ...), "append only supports trivially copyable types");
            assert(m_Stride && "vertex layout must be defined before appending");

            ([&] {
                const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&args);
                m_Data.insert(m_Data.end(), ptr, ptr + sizeof(args));
            }(), ...);

            m_Dirty = true;
        }

        template<typename T>
        void PushInstanceLayout(unsigned int count, bool normalized = false) {
            assert(m_Stride && "vertex layout must be defined before the instance layout");

            if (!m_VAO) glGenVertexArrays(1, &m_VAO);

            m_InstanceLayout.push_back({
                .Count = count,
                .Type = TypeTraits<T>::Type,
                .Offset = m_InstanceStride,
                .Normalized = normalized
            });

            m_InstanceStride += count * sizeof(T);
        }

        template<typename... Args>
        void AppendInstance(Args... args) {
            static_assert((std::is_trivially_copyable_v<Args> && ...), "append only supports trivially copyable types");
            assert(m_InstanceStride && "instance layout must be defined before appending");

            ([&] {
                const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&args);
                m_InstanceData.insert(m_InstanceData.end(), ptr, ptr + sizeof(args));
            }(), ...);

            m_Dirty = true;
        }

        template<typename... Args>
        void AppendIndices(Args... indices) {
            static_assert((std::is_integral_v<Args> && ...), "indices have to be integers");

            (m_Indices.push_back(static_cast<unsigned int>(indices)), ...);

            m_Dirty = true;
        }

        void SetPrimitiveType(PrimitiveType type);

        void SetUsage(BufferUsage usage);

        void Clear();

        void ClearIndices();
        void ClearInstances();

        void Upload() const;

        void Draw() const;
        void Draw(const SSBO& buffer) const;

        void DrawInstanced() const;
        void DrawInstanced(unsigned int instanceCount) const;

        void DrawEmpty(unsigned int vertexCount, unsigned int instanceCount = 1) const;

        unsigned int GetVertexCount() const;
        unsigned int GetIndexCount() const;
        unsigned int GetInstanceCount() const;
    };
}
