#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <unordered_map>

#include "Formats.hpp"

using namespace gl;

#pragma region Text

static std::string_view Trim(std::string_view text) {
    constexpr const char* Spaces = " \t\r\n";

    const std::size_t first = text.find_first_not_of(Spaces);
    if (first == std::string_view::npos) return {};

    return text.substr(first, text.find_last_not_of(Spaces) - first + 1);
}

static std::string_view Next(std::string_view& line) {
    line.remove_prefix(std::min(line.find_first_not_of(" \t"), line.size()));

    const std::size_t end = std::min(line.find_first_of(" \t"), line.size());
    const std::string_view token = line.substr(0, end);
    line.remove_prefix(end);

    return token;
}

static bool ToFloat(std::string_view token, float& value) {
    if (!token.empty() && token.front() == '+') token.remove_prefix(1);

    const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), value);
    return error == std::errc() && end == token.data() + token.size();
}

static bool ToInt(std::string_view token, int& value) {
    if (!token.empty() && token.front() == '+') token.remove_prefix(1);

    const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), value);
    return error == std::errc() && end == token.data() + token.size();
}

static int Floats(std::string_view line, float* values, int max) {
    int count = 0;

    while (count < max) {
        const std::string_view token = Next(line);
        if (token.empty() || !ToFloat(token, values[count])) break;

        ++count;
    }

    return count;
}

static std::string Lowercase(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

template <typename Fn>
static void ForEachLine(const std::string& text, Fn&& callback) {
    std::string joined;
    std::size_t position = 0;

    while (position < text.size()) {
        std::size_t end = text.find('\n', position);
        if (end == std::string::npos) end = text.size();

        std::string_view line = Trim(std::string_view(text).substr(position, end - position));
        position = end + 1;

        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '#' && (i == 0 || line[i - 1] == ' ' || line[i - 1] == '\t')) {
                line = Trim(line.substr(0, i));
                break;
            }
        }

        if (!line.empty() && line.back() == '\\') {
            joined.append(line.substr(0, line.size() - 1));
            joined += ' ';
            continue;
        }

        if (!joined.empty()) {
            joined.append(line);
            callback(std::string_view(joined));
            joined.clear();
        }

        else if (!line.empty()) {
            callback(line);
        }
    }

    if (!joined.empty()) callback(std::string_view(joined));
}

#pragma region Materials

static Vector3f ReadColor(std::string_view line, Vector3f fallback) {
    float v[3];
    const int count = Floats(line, v, 3);

    if (count == 1) return Vector3f(v[0], v[0], v[0]);
    if (count == 3) return Vector3f(v[0], v[1], v[2]);

    return fallback;
}

static float ReadFloat(std::string_view line, float fallback) {
    float value;
    return Floats(line, &value, 1) == 1 ? value : fallback;
}

static std::filesystem::path ReadMap(std::string_view line, const std::filesystem::path& folder) {
    struct Option {
        std::string_view Name;
        int Count;
        bool Numeric;
    };

    static constexpr Option Options[]{
        {"-blendu", 1, false}, {"-blendv", 1, false}, {"-cc", 1, false}, {"-clamp", 1, false},
        {"-imfchan", 1, false}, {"-type", 1, false},
        {"-bm", 1, true}, {"-boost", 1, true}, {"-texres", 1, true},
        {"-mm", 2, true}, {"-o", 3, true}, {"-s", 3, true}, {"-t", 3, true}
    };

    while (true) {
        std::string_view probe = line;
        const std::string_view token = Next(probe);

        const auto option = std::find_if(std::begin(Options), std::end(Options), [&](const Option& o) { return o.Name == token; });
        if (option == std::end(Options)) break;

        line = probe;

        for (int i = 0; i < option->Count; ++i) {
            std::string_view ahead = line;
            const std::string_view value = Next(ahead);

            float ignored;
            if (value.empty() || (option->Numeric && !ToFloat(value, ignored))) break;

            line = ahead;
        }
    }

    std::string name(Trim(line));
    if (name.empty()) return {};

    std::replace(name.begin(), name.end(), '\\', '/');

    return detail::ResolveTexture((folder / std::filesystem::path(name)).lexically_normal(), folder);
}

static void LoadMaterials(
    const std::filesystem::path& filepath,
    std::vector<Model::Material>& materials,
    std::unordered_map<std::string, int>& names
) {
    std::string contents;

    if (!detail::ReadFile(filepath, contents)) {
        std::cerr << "[MODEL WARNING] failed to open " << filepath.string() << std::endl;
        return;
    }

    const std::filesystem::path folder = filepath.parent_path();
    int current = -1;

    ForEachLine(contents, [&](std::string_view line) {
        const std::string key = Lowercase(Next(line));

        if (key == "newmtl") {
            Model::Material& material = materials.emplace_back();
            material.Name = std::string(Trim(line));

            current = static_cast<int>(materials.size()) - 1;
            names[material.Name] = current;
            return;
        }

        if (current < 0) return;
        Model::Material& material = materials[current];

        if (key == "ka") material.Ambient = ReadColor(line, material.Ambient);
        else if (key == "kd") material.Diffuse = ReadColor(line, material.Diffuse);
        else if (key == "ks") material.Specular = ReadColor(line, material.Specular);
        else if (key == "ke") material.Emission = ReadColor(line, material.Emission);
        else if (key == "ns") material.Shininess = ReadFloat(line, material.Shininess);
        else if (key == "ni") material.IndexOfRefraction = ReadFloat(line, material.IndexOfRefraction);
        else if (key == "tr") material.Opacity = 1.f - ReadFloat(line, 0.f);

        else if (key == "d") {
            std::string_view rest = line;
            if (Next(rest) == "-halo") line = rest;

            material.Opacity = ReadFloat(line, material.Opacity);
        }

        else if (key == "illum") {
            int model;
            if (ToInt(Next(line), model)) material.Illumination = model;
        }

        else if (key == "pr") material.Roughness = ReadFloat(line, 1.f);
        else if (key == "pm") material.Metallic = ReadFloat(line, 0.f);

        else if (key == "map_ka") material.AmbientMap = ReadMap(line, folder);
        else if (key == "map_kd") material.DiffuseMap = ReadMap(line, folder);
        else if (key == "map_ks") material.SpecularMap = ReadMap(line, folder);
        else if (key == "map_ns") material.ShininessMap = ReadMap(line, folder);
        else if (key == "map_ke") material.EmissionMap = ReadMap(line, folder);
        else if (key == "map_d") material.OpacityMap = ReadMap(line, folder);
        else if (key == "map_bump" || key == "bump") material.BumpMap = ReadMap(line, folder);
        else if (key == "norm") material.NormalMap = ReadMap(line, folder);
        else if (key == "map_pr") material.RoughnessMap = ReadMap(line, folder);
        else if (key == "map_pm") material.MetallicMap = ReadMap(line, folder);
        });
}

#pragma region Geometry

namespace {
    struct Corner {
        int V{-1}, T{-1}, N{-1};
    };

    struct Key {
        int V, T, N;
        int Smoothing;
        std::uint32_t Face;

        bool operator==(const Key&) const = default;
    };

    struct KeyHash {
        std::size_t operator()(const Key& key) const noexcept {
            std::size_t hash = 1469598103934665603ull;

            for (const std::size_t part : {
                static_cast<std::size_t>(key.V), static_cast<std::size_t>(key.T), static_cast<std::size_t>(key.N),
                    static_cast<std::size_t>(key.Smoothing), static_cast<std::size_t>(key.Face)
            }) {
                hash = (hash ^ part) * 1099511628211ull;
            }

            return hash;
        }
    };

    struct Group {
        std::string Name;
        int Material;
        std::vector<std::uint32_t> Indices;
    };
}

static bool Resolve(int raw, int count, int& index) {
    if (raw == 0) {
        index = -1;
        return true;
    }

    index = raw > 0 ? raw - 1 : count + raw;
    return index >= 0 && index < count;
}

static bool ParseCorner(std::string_view token, int raw[3]) {
    raw[0] = raw[1] = raw[2] = 0;

    for (int i = 0; i < 3; ++i) {
        const std::size_t slash = token.find('/');
        const std::string_view part = token.substr(0, slash);

        if (!part.empty() && !ToInt(part, raw[i])) return false;
        if (slash == std::string_view::npos) break;

        token.remove_prefix(slash + 1);
    }

    return raw[0] != 0;
}

bool detail::LoadObj(const std::filesystem::path& filepath, std::vector<Model::Mesh>& meshes, std::vector<Model::Material>& materials) {
    std::string contents;

    if (!ReadFile(filepath, contents)) {
        std::cerr << "[MODEL ERROR] failed to open " << filepath.string() << std::endl;
        return false;
    }

    const std::filesystem::path folder = filepath.parent_path();

    std::vector<Vector3f> positions, normals;
    std::vector<Vector2f> texCoords;

    std::unordered_map<std::string, int> materialNames;

    std::vector<Group> groups;
    std::vector<Model::Vertex> pool;
    std::unordered_map<Key, std::uint32_t, KeyHash> lookup;

    std::string object, group;
    int material = -1, smoothing = 0;
    int current = -1;

    std::uint32_t faceCount = 0, skipped = 0;

    std::vector<Corner> corners;
    std::vector<Vector3f> polygon;
    std::vector<std::uint32_t> triangles, ids;

    ForEachLine(contents, [&](std::string_view line) {
        const std::string_view key = Next(line);

        if (key == "v") {
            float v[3];
            if (Floats(line, v, 3) == 3) positions.emplace_back(v[0], v[1], v[2]);
        }

        else if (key == "vn") {
            float v[3];
            if (Floats(line, v, 3) == 3) normals.emplace_back(v[0], v[1], v[2]);
        }

        else if (key == "vt") {
            float v[2]{};
            if (Floats(line, v, 2) >= 1) texCoords.emplace_back(v[0], v[1]);
        }

        else if (key == "o") {
            object = std::string(Trim(line));
            current = -1;
        }

        else if (key == "g") {
            group = std::string(Trim(line));
            current = -1;
        }

        else if (key == "s") {
            const std::string_view value = Next(line);
            int id;

            smoothing = ToInt(value, id) ? std::max(id, 0) : 0;
        }

        else if (key == "mtllib") {
            const std::string_view names = Trim(line);

            if (std::filesystem::exists(folder / std::string(names))) {
                LoadMaterials(folder / std::string(names), materials, materialNames);
            }

            else {
                std::string_view rest = names;

                while (!rest.empty()) {
                    const std::string_view name = Next(rest);
                    if (!name.empty()) LoadMaterials(folder / std::string(name), materials, materialNames);
                }
            }
        }

        else if (key == "usemtl") {
            const auto it = materialNames.find(std::string(Trim(line)));
            material = it != materialNames.end() ? it->second : -1;
            current = -1;
        }

        else if (key == "f") {
            corners.clear();
            bool valid = true;

            for (std::string_view token = Next(line); !token.empty(); token = Next(line)) {
                int raw[3];
                Corner corner;

                if (
                    !ParseCorner(token, raw) ||
                    !Resolve(raw[0], static_cast<int>(positions.size()), corner.V) ||
                    !Resolve(raw[1], static_cast<int>(texCoords.size()), corner.T) ||
                    !Resolve(raw[2], static_cast<int>(normals.size()), corner.N)
                ) {
                    valid = false;
                    break;
                }

                corners.push_back(corner);
            }

            if (!valid || corners.size() < 3) {
                ++skipped;
                return;
            }

            polygon.clear();
            for (const Corner& corner : corners) polygon.push_back(positions[corner.V]);

            triangles.clear();
            Triangulate(polygon, triangles);

            if (current < 0) {
                current = static_cast<int>(groups.size());
                groups.push_back({group.empty() ? object : group, material, {}});
            }

            const Vector3f flat = FaceNormal(polygon);
            const std::uint32_t face = ++faceCount;

            ids.resize(corners.size());

            for (std::size_t i = 0; i < corners.size(); ++i) {
                const Corner& corner = corners[i];

                const bool hasNormal = corner.N >= 0;
                const bool isFlat = !hasNormal && smoothing == 0;

                const Key vertexKey{corner.V, corner.T, corner.N, hasNormal ? 0 : smoothing, isFlat ? face : 0u};
                const auto [it, added] = lookup.try_emplace(vertexKey, static_cast<std::uint32_t>(pool.size()));

                if (added) {
                    Model::Vertex vertex;
                    vertex.Position = positions[corner.V];
                    vertex.Normal = hasNormal ? normals[corner.N] : isFlat ? flat : Vector3f();
                    if (corner.T >= 0) vertex.TexCoord = texCoords[corner.T];

                    pool.push_back(vertex);
                }

                ids[i] = it->second;
            }

            for (const std::uint32_t index : triangles) groups[current].Indices.push_back(ids[index]);
        }
        });

    if (skipped > 0) {
        std::cerr << "[MODEL WARNING] skipped " << skipped << " invalid faces in " << filepath.string() << std::endl;
    }

    std::vector<std::uint32_t> all;

    for (const Group& g : groups) all.insert(all.end(), g.Indices.begin(), g.Indices.end());

    if (all.empty()) {
        std::cerr << "[MODEL ERROR] no faces in " << filepath.string() << std::endl;
        return false;
    }

    GenerateNormals(pool, all);

    std::vector<std::uint32_t> remap(pool.size(), UINT32_MAX);
    std::vector<std::uint32_t> touched;

    for (Group& g : groups) {
        if (g.Indices.empty()) continue;

        Model::Mesh& mesh = meshes.emplace_back();
        mesh.Name = std::move(g.Name);
        mesh.MaterialIndex = g.Material;
        mesh.Indices.reserve(g.Indices.size());

        touched.clear();

        for (const std::uint32_t index : g.Indices) {
            if (remap[index] == UINT32_MAX) {
                remap[index] = static_cast<std::uint32_t>(mesh.Vertices.size());
                mesh.Vertices.push_back(pool[index]);
                touched.push_back(index);
            }

            mesh.Indices.push_back(remap[index]);
        }

        for (const std::uint32_t index : touched) remap[index] = UINT32_MAX;
    }

    return true;
}
