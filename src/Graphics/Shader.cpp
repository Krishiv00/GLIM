#include <cassert>
#include <fstream>
#include <stdexcept>

#ifndef NDEBUG
#include <iostream>
#endif

#include "GLIM/Graphics/Shader.hpp"

using namespace gl;

static std::string ReadFile(const std::filesystem::path& filepath) {
    std::ifstream file(filepath, std::ios::in);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + filepath.string());
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

#ifndef NDEBUG

static bool CheckShaderCompile(GLuint shader, const std::string& name) {
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        char infoLog[1024];
        glGetShaderInfoLog(shader, 1024, nullptr, infoLog);

        std::cerr << "[SHADER ERROR] (" << name << "):" << std::endl << infoLog << std::endl;

        return false;
    }

    return true;
}

static bool CheckProgramLink(GLuint program) {
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        char infoLog[1024];
        glGetProgramInfoLog(program, 1024, nullptr, infoLog);

        std::cerr << "[PROGRAM LINK ERROR]:" << std::endl << infoLog << std::endl;

        return false;
    }

    return true;
}

#endif

Shader::Shader(std::string_view vertSource, std::string_view fragSource) {
    (void)LoadFromSource(vertSource, fragSource);
}

Shader::~Shader() {
    if (m_Handle) glDeleteProgram(m_Handle);
}

bool Shader::LoadFromFile(const std::filesystem::path& vertFilepath, const std::filesystem::path& fragFilepath) {
    const bool success = LoadFromSource(ReadFile(vertFilepath), ReadFile(fragFilepath));

#ifndef NDEBUG
    if (!success) {
        std::cerr << "[SHADER ERROR] failed to load " << vertFilepath.string() << " and " << fragFilepath.string() << std::endl;
    }
#endif

    return success;
}

bool Shader::LoadFromSource(std::string_view vertSource, std::string_view fragSource) {
    if (m_Handle) glDeleteProgram(m_Handle);
    m_Uniforms.Clear();

    // create objects
    m_Handle = glCreateProgram();

    Use();

    const unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    const unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    // compile shaders
    const std::string vertSrc(vertSource);
    const char* vertexShaderSource = vertSrc.c_str();
    glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
    glCompileShader(vertexShader);

#ifndef NDEBUG
    if (!CheckShaderCompile(vertexShader, "VERTEX")) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return false;
    }
#endif

    const std::string fragSrc(fragSource);
    const char* fragmentShaderSource = fragSrc.c_str();
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
    glCompileShader(fragmentShader);

#ifndef NDEBUG
    if (!CheckShaderCompile(fragmentShader, "FRAGMENT")) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return false;
    }
#endif

    // link shaders
    glAttachShader(m_Handle, vertexShader);
    glAttachShader(m_Handle, fragmentShader);
    glLinkProgram(m_Handle);

#ifndef NDEBUG
    if (!CheckProgramLink(m_Handle)) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        glDeleteProgram(m_Handle);
        m_Handle = 0u;

        return false;
    }
#endif

    // cleanup
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    Use();

    return true;
}

void Shader::Use() const {
    glUseProgram(m_Handle);
}

#pragma region Compute Shader

ComputeShader::ComputeShader(std::string_view source) {
    (void)LoadFromSource(source);
}

ComputeShader::~ComputeShader() {
    if (m_Handle) glDeleteProgram(m_Handle);
}

bool ComputeShader::LoadFromFile(const std::filesystem::path& filepath) {
    const bool success = LoadFromSource(ReadFile(filepath));

#ifndef NDEBUG
    if (!success) std::cerr << "[SHADER ERROR] failed to load " << filepath.string() << std::endl;
#endif

    return success;
}

bool ComputeShader::LoadFromSource(std::string_view source) {
    if (m_Handle) glDeleteProgram(m_Handle);
    m_Uniforms.Clear();

    // create objects
    m_Handle = glCreateProgram();

    const unsigned int computeShader = glCreateShader(GL_COMPUTE_SHADER);

    // compile shader
    const std::string src(source);
    const char* computeShaderSource = src.c_str();
    glShaderSource(computeShader, 1, &computeShaderSource, nullptr);
    glCompileShader(computeShader);

#ifndef NDEBUG
    if (!CheckShaderCompile(computeShader, "COMPUTE")) {
        glDeleteShader(computeShader);
        glDeleteProgram(m_Handle);
        m_Handle = 0u;

        return false;
    }
#endif

    // link shader
    glAttachShader(m_Handle, computeShader);
    glLinkProgram(m_Handle);

#ifndef NDEBUG
    if (!CheckProgramLink(m_Handle)) {
        glDeleteShader(computeShader);
        glDeleteProgram(m_Handle);
        m_Handle = 0u;

        return false;
    }
#endif

    // cleanup
    glDeleteShader(computeShader);

    int localSize[3] = {1, 1, 1};
    glGetProgramiv(m_Handle, GL_COMPUTE_WORK_GROUP_SIZE, localSize);

    m_LocalSize = Vector3u(
        static_cast<unsigned int>(localSize[0]),
        static_cast<unsigned int>(localSize[1]),
        static_cast<unsigned int>(localSize[2])
    );

    Use();

    return true;
}

void ComputeShader::Use() const {
    glUseProgram(m_Handle);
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
