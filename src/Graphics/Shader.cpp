#include <cassert>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <sstream>
#include <vector>

#include "GLIM/Graphics/Shader.hpp"

using namespace gl;

unsigned int ShaderBase::s_CurrentlyBound{0u};

static bool ReadFile(const std::filesystem::path& filepath, std::string& out) {
    std::ifstream file(filepath, std::ios::in);

    if (!file.is_open()) {
        std::cerr << "[SHADER ERROR] failed to open file: " << filepath.string() << std::endl;
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    out = buffer.str();

    return true;
}

static unsigned int CompileStage(unsigned int type, std::string_view source, const char* name) {
    const unsigned int stage = glCreateShader(type);

    const std::string src(source);
    const char* srcPtr = src.c_str();

    glShaderSource(stage, 1, &srcPtr, nullptr);
    glCompileShader(stage);

    GLint success = 0;
    glGetShaderiv(stage, GL_COMPILE_STATUS, &success);

    if (!success) {
        GLint length = 0;
        glGetShaderiv(stage, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> infoLog(static_cast<std::size_t>(length > 1 ? length : 1));
        glGetShaderInfoLog(stage, static_cast<GLsizei>(infoLog.size()), nullptr, infoLog.data());

        std::cerr << "[SHADER ERROR] (" << name << "):" << std::endl << infoLog.data() << std::endl;

        glDeleteShader(stage);

        return 0u;
    }

    return stage;
}

static unsigned int LinkProgram(std::initializer_list<unsigned int> stages) {
    const unsigned int program = glCreateProgram();

    for (const unsigned int stage : stages) glAttachShader(program, stage);

    glLinkProgram(program);

    for (const unsigned int stage : stages) glDetachShader(program, stage);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> infoLog(static_cast<std::size_t>(length > 1 ? length : 1));
        glGetProgramInfoLog(program, static_cast<GLsizei>(infoLog.size()), nullptr, infoLog.data());

        std::cerr << "[PROGRAM LINK ERROR]:" << std::endl << infoLog.data() << std::endl;

        glDeleteProgram(program);

        return 0u;
    }

    return program;
}

#pragma region Shader Base

void ShaderBase::Release() noexcept {
    if (!m_Handle) return;

    if (s_CurrentlyBound == m_Handle) {
        glUseProgram(0);
        s_CurrentlyBound = 0u;
    }

    glDeleteProgram(m_Handle);

    m_Handle = 0u;
    m_Uniforms.Clear();
}

void ShaderBase::Adopt(unsigned int program) noexcept {
    Release();

    m_Handle = program;
}

void ShaderBase::Use() const {
    if (s_CurrentlyBound == m_Handle) return;

    glUseProgram(m_Handle);
    s_CurrentlyBound = m_Handle;
}

#pragma region Shader

Shader::Shader(std::string_view vertSource, std::string_view fragSource) {
    (void)LoadFromSource(vertSource, fragSource);
}

bool Shader::LoadFromFile(const std::filesystem::path& vertFilepath, const std::filesystem::path& fragFilepath) {
    std::string vertSource, fragSource;
    if (!ReadFile(vertFilepath, vertSource) || !ReadFile(fragFilepath, fragSource)) return false;

    const bool success = LoadFromSource(vertSource, fragSource);

    if (!success) {
        std::cerr << "[SHADER ERROR] failed to load " << vertFilepath.string() << " and " << fragFilepath.string() << std::endl;
    }

    return success;
}

bool Shader::LoadFromSource(std::string_view vertSource, std::string_view fragSource) {
    const unsigned int vertexShader = CompileStage(GL_VERTEX_SHADER, vertSource, "VERTEX");
    if (!vertexShader) return false;

    const unsigned int fragmentShader = CompileStage(GL_FRAGMENT_SHADER, fragSource, "FRAGMENT");

    if (!fragmentShader) {
        glDeleteShader(vertexShader);
        return false;
    }

    const unsigned int program = LinkProgram({vertexShader, fragmentShader});

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // a failed load leaves the shader that was loaded before untouched
    if (!program) return false;

    Adopt(program);

    return true;
}

#pragma region Compute Shader

ComputeShader::ComputeShader(std::string_view source) {
    (void)LoadFromSource(source);
}

bool ComputeShader::LoadFromFile(const std::filesystem::path& filepath) {
    std::string source;
    if (!ReadFile(filepath, source)) return false;

    const bool success = LoadFromSource(source);

    if (!success) {
        std::cerr << "[SHADER ERROR] failed to load " << filepath.string() << std::endl;
    }

    return success;
}

bool ComputeShader::LoadFromSource(std::string_view source) {
    const unsigned int computeShader = CompileStage(GL_COMPUTE_SHADER, source, "COMPUTE");
    if (!computeShader) return false;

    const unsigned int program = LinkProgram({computeShader});

    glDeleteShader(computeShader);

    // a failed load leaves the shader that was loaded before untouched
    if (!program) return false;

    int localSize[3] = {1, 1, 1};
    glGetProgramiv(program, GL_COMPUTE_WORK_GROUP_SIZE, localSize);

    m_LocalSize = Vector3u(
        static_cast<unsigned int>(localSize[0]),
        static_cast<unsigned int>(localSize[1]),
        static_cast<unsigned int>(localSize[2])
    );

    Adopt(program);

    return true;
}

void ComputeShader::Dispatch(unsigned int x, unsigned int y, unsigned int z) const {
    assert(m_Handle && "compute shader has not been loaded yet");

    Use();
    glDispatchCompute(x, y, z);
}

void ComputeShader::DispatchThreads(unsigned int x, unsigned int y, unsigned int z) const {
    Dispatch(
        (x + m_LocalSize.x - 1u) / m_LocalSize.x,
        (y + m_LocalSize.y - 1u) / m_LocalSize.y,
        (z + m_LocalSize.z - 1u) / m_LocalSize.z
    );
}
