#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <numeric>

#include "Formats.hpp"

using namespace gl;

bool detail::ReadFile(const std::filesystem::path& filepath, std::string& contents) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) return false;

    contents.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());

    return true;
}

static std::string Lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::filesystem::path detail::ResolveTexture(const std::filesystem::path& path, const std::filesystem::path& root) {
    namespace fs = std::filesystem;
    std::error_code error;

    if (path.empty() || fs::is_regular_file(path, error)) return path;

    const std::string name = Lower(path.filename().string());
    const std::string stem = Lower(path.stem().string());

    static const char* formats[]{".png", ".jpg", ".jpeg", ".tga", ".bmp"};
    fs::path stemMatch;

    int visited = 0;
    for (fs::recursive_directory_iterator it(root.empty() ? fs::path(".") : root, fs::directory_options::skip_permission_denied, error), end; !error && it != end && visited < 20000; it.increment(error), ++visited) {
        if (!it->is_regular_file(error)) continue;

        if (Lower(it->path().filename().string()) == name) return it->path();

        if (stemMatch.empty() && Lower(it->path().stem().string()) == stem) {
            const std::string extension = Lower(it->path().extension().string());
            if (std::find(std::begin(formats), std::end(formats), extension) != std::end(formats)) stemMatch = it->path();
        }
    }

    if (stemMatch.empty()) std::fprintf(stderr, "[MODEL WARNING] texture %s not found near the model\n", path.string().c_str());
    return stemMatch;
}

Vector3f detail::FaceNormal(const std::vector<Vector3f>& polygon) {
    Vector3f sum;

    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vector3f& a = polygon[i];
        const Vector3f& b = polygon[(i + 1) % polygon.size()];

        sum.x += (a.y - b.y) * (a.z + b.z);
        sum.y += (a.z - b.z) * (a.x + b.x);
        sum.z += (a.x - b.x) * (a.y + b.y);
    }

    const float lengthSquared = sum.LengthSquared();
    if (!(lengthSquared > 1e-30f)) return Vector3f();

    return sum * (1.f / std::sqrt(lengthSquared));
}

static float Cross2(Vector2f a, Vector2f b, Vector2f c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

void detail::Triangulate(const std::vector<Vector3f>& polygon, std::vector<std::uint32_t>& triangles) {
    const std::uint32_t count = static_cast<std::uint32_t>(polygon.size());
    if (count < 3) return;

    const Vector3f normal = FaceNormal(polygon);

    if (count == 3 || normal.LengthSquared() == 0.f) {
        for (std::uint32_t i = 1; i + 1 < count; ++i) {
            triangles.insert(triangles.end(), {0u, i, i + 1});
        }

        return;
    }

    // flatten onto the polygon plane
    const Vector3f helper = std::abs(normal.x) < 0.9f ? Vector3f(1.f, 0.f, 0.f) : Vector3f(0.f, 1.f, 0.f);
    const Vector3f tangent = normal.Cross(helper).Normalize();
    const Vector3f bitangent = normal.Cross(tangent);

    std::vector<Vector2f> flat(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        flat[i] = Vector2f(polygon[i].Dot(tangent), polygon[i].Dot(bitangent));
    }

    std::vector<std::uint32_t> ring(count);
    std::iota(ring.begin(), ring.end(), 0u);

    std::size_t at = 0, misses = 0;

    while (ring.size() > 3) {
        const std::size_t size = ring.size();
        const std::uint32_t prev = ring[(at + size - 1) % size], cur = ring[at], next = ring[(at + 1) % size];

        const Vector2f a = flat[prev], b = flat[cur], c = flat[next];
        bool ear = Cross2(a, b, c) >= 0.f;

        for (std::size_t i = 0; ear && i < size; ++i) {
            const std::uint32_t other = ring[i];
            if (other == prev || other == cur || other == next) continue;

            const Vector2f p = flat[other];
            if (p == a || p == b || p == c) continue;

            if (Cross2(a, b, p) >= 0.f && Cross2(b, c, p) >= 0.f && Cross2(c, a, p) >= 0.f) ear = false;
        }

        if (ear || misses >= size) {
            triangles.insert(triangles.end(), {prev, cur, next});
            ring.erase(ring.begin() + static_cast<std::ptrdiff_t>(at));

            at %= ring.size();
            misses = 0;
        }

        else {
            at = (at + 1) % size;
            ++misses;
        }
    }

    triangles.insert(triangles.end(), {ring[0], ring[1], ring[2]});
}

void detail::GenerateNormals(std::vector<Model::Vertex>& vertices, const std::vector<std::uint32_t>& indices) {
    std::vector<Vector3f> sums(vertices.size());

    for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
        const std::uint32_t id[3]{indices[i], indices[i + 1], indices[i + 2]};
        const Vector3f p[3]{vertices[id[0]].Position, vertices[id[1]].Position, vertices[id[2]].Position};

        const Vector3f cross = (p[1] - p[0]).Cross(p[2] - p[0]);
        const float lengthSquared = cross.LengthSquared();
        if (!(lengthSquared > 1e-30f)) continue;

        const Vector3f normal = cross * (1.f / std::sqrt(lengthSquared));

        for (int corner = 0; corner < 3; ++corner) {
            if (vertices[id[corner]].Normal != Vector3f()) continue;

            const Vector3f e1 = p[(corner + 1) % 3] - p[corner];
            const Vector3f e2 = p[(corner + 2) % 3] - p[corner];
            const float cosine = std::clamp(e1.Dot(e2) / (e1.Length() * e2.Length()), -1.f, 1.f);

            sums[id[corner]] += normal * std::acos(cosine);
        }
    }

    for (std::size_t i = 0; i < vertices.size(); ++i) {
        if (vertices[i].Normal != Vector3f()) continue;

        const float lengthSquared = sums[i].LengthSquared();
        vertices[i].Normal = lengthSquared > 1e-30f ? sums[i] * (1.f / std::sqrt(lengthSquared)) : Vector3f(0.f, 1.f, 0.f);
    }
}
