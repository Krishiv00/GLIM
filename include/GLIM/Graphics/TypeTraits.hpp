#pragma once

#include <cstddef>

#include "GL/glew.h"
#include "glm/glm.hpp"
#include "glm/gtc/type_ptr.hpp"

#include "GLIM/Graphics/Color.hpp"
#include "GLIM/System/Vector2.hpp"
#include "GLIM/System/Vector3.hpp"

namespace gl {
#pragma region Types

    template<typename T>
    struct TypeTraits;

    template<>
    struct TypeTraits<float> {
        static constexpr inline const unsigned int Type = GL_FLOAT;
    };

    template<>
    struct TypeTraits<unsigned int> {
        static constexpr inline const unsigned int Type = GL_UNSIGNED_INT;
    };

    template<>
    struct TypeTraits<unsigned char> {
        static constexpr inline const unsigned int Type = GL_UNSIGNED_BYTE;
    };

    template<>
    struct TypeTraits<signed char> {
        static constexpr inline const unsigned int Type = GL_BYTE;
    };

    template<>
    struct TypeTraits<unsigned short> {
        static constexpr inline const unsigned int Type = GL_UNSIGNED_SHORT;
    };

    template<>
    struct TypeTraits<short> {
        static constexpr inline const unsigned int Type = GL_SHORT;
    };

    template<>
    struct TypeTraits<int> {
        static constexpr inline const unsigned int Type = GL_INT;
    };

#pragma region Uniforms

    template<typename T, std::size_t N>
    struct UniformTraits;

    template<>
    struct UniformTraits<float, 1> {
        static void Set(GLint loc, float v0) {
            glUniform1f(loc, v0);
        }
    };

    template<>
    struct UniformTraits<float, 2> {
        static void Set(GLint loc, float v0, float v1) {
            glUniform2f(loc, v0, v1);
        }
    };

    template<>
    struct UniformTraits<float, 3> {
        static void Set(GLint loc, float v0, float v1, float v2) {
            glUniform3f(loc, v0, v1, v2);
        }
    };

    template<>
    struct UniformTraits<float, 4> {
        static void Set(GLint loc, float v0, float v1, float v2, float v3) {
            glUniform4f(loc, v0, v1, v2, v3);
        }
    };

    template<>
    struct UniformTraits<int, 1> {
        static void Set(GLint loc, int v0) {
            glUniform1i(loc, v0);
        }
    };

    template<>
    struct UniformTraits<int, 2> {
        static void Set(GLint loc, int v0, int v1) {
            glUniform2i(loc, v0, v1);
        }
    };

    template<>
    struct UniformTraits<int, 3> {
        static void Set(GLint loc, int v0, int v1, int v2) {
            glUniform3i(loc, v0, v1, v2);
        }
    };

    template<>
    struct UniformTraits<int, 4> {
        static void Set(GLint loc, int v0, int v1, int v2, int v3) {
            glUniform4i(loc, v0, v1, v2, v3);
        }
    };

    template<>
    struct UniformTraits<unsigned int, 1> {
        static void Set(GLint loc, unsigned int v0) {
            glUniform1ui(loc, v0);
        }
    };

    template<>
    struct UniformTraits<unsigned int, 2> {
        static void Set(GLint loc, unsigned int v0, unsigned int v1) {
            glUniform2ui(loc, v0, v1);
        }
    };

    template<>
    struct UniformTraits<unsigned int, 3> {
        static void Set(GLint loc, unsigned int v0, unsigned int v1, unsigned int v2) {
            glUniform3ui(loc, v0, v1, v2);
        }
    };

    template<>
    struct UniformTraits<unsigned int, 4> {
        static void Set(GLint loc, unsigned int v0, unsigned int v1, unsigned int v2, unsigned int v3) {
            glUniform4ui(loc, v0, v1, v2, v3);
        }
    };

    template<>
    struct UniformTraits<Vector2f, 1> {
        static void Set(GLint loc, Vector2f vec) {
            glUniform2f(loc, vec.x, vec.y);
        }
    };

    template<>
    struct UniformTraits<glm::vec2, 1> {
        static void Set(GLint loc, glm::vec2 vec) {
            glUniform2f(loc, vec.x, vec.y);
        }
    };

    template<>
    struct UniformTraits<Vector3f, 1> {
        static void Set(GLint loc, Vector3f vec) {
            glUniform3f(loc, vec.x, vec.y, vec.z);
        }
    };

    template<>
    struct UniformTraits<glm::vec3, 1> {
        static void Set(GLint loc, glm::vec3 vec) {
            glUniform3f(loc, vec.x, vec.y, vec.z);
        }
    };

    template<>
    struct UniformTraits<bool, 1> {
        static void Set(GLint loc, bool v0) {
            glUniform1i(loc, v0 ? 1 : 0);
        }
    };

    template<>
    struct UniformTraits<glm::vec4, 1> {
        static void Set(GLint loc, glm::vec4 vec) {
            glUniform4f(loc, vec.x, vec.y, vec.z, vec.w);
        }
    };

    template<>
    struct UniformTraits<Color, 1> {
        static void Set(GLint loc, Color color) {
            glUniform4f(loc, color.r, color.g, color.b, color.a);
        }
    };

    template<>
    struct UniformTraits<glm::mat3, 1> {
        static void Set(GLint loc, const glm::mat3& mat) {
            glUniformMatrix3fv(loc, 1, GL_FALSE, glm::value_ptr(mat));
        }
    };

    template<>
    struct UniformTraits<glm::mat4, 1> {
        static void Set(GLint loc, const glm::mat4& mat) {
            glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(mat));
        }
    };

#pragma region Primitives

    enum class PrimitiveType {
        Points = GL_POINTS,
        Lines = GL_LINES,
        LineStrip = GL_LINE_STRIP,
        Triangles = GL_TRIANGLES,
        TriangleStrip = GL_TRIANGLE_STRIP,
        TriangleFan = GL_TRIANGLE_FAN
    };

#pragma region Buffers

    enum class BufferUsage {
        Static = GL_STATIC_DRAW,
        Dynamic = GL_DYNAMIC_DRAW,
        Stream = GL_STREAM_DRAW
    };

#pragma region Barriers

    enum class BarrierType : unsigned int {
        VertexAttributes = GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT,
        TextureFetch = GL_TEXTURE_FETCH_BARRIER_BIT,
        Image = GL_SHADER_IMAGE_ACCESS_BARRIER_BIT,
        BufferUpdate = GL_BUFFER_UPDATE_BARRIER_BIT,
        Storage = GL_SHADER_STORAGE_BARRIER_BIT,
        All = GL_ALL_BARRIER_BITS
    };

    [[nodiscard]]
    constexpr inline BarrierType operator|(BarrierType lhs, BarrierType rhs) noexcept {
        return static_cast<BarrierType>(static_cast<unsigned int>(lhs) | static_cast<unsigned int>(rhs));
    }
}
