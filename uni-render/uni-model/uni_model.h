#pragma once
//======================================================================
//  uni/uni-render/uni-model/uni_model.h -- Wavefront OBJ loading
//----------------------------------------------------------------------
//  The old uni-graphics/unimodel.h had three problems:
//    * it kept a reference to the AssetsManager std::any storage it was
//      itself stored in (a self reference that made Model fragile and
//      non-copyable in practice)
//    * it threw straight out of std::stoi on malformed faces
//    * it silently accepted a missing file (empty model, no diagnostics)
//  The loader now reports errors through a return value, keeps every
//  index in range, and Model is a plain movable value type.
//
//  Old -> new:
//      Model(name, path, storage)     -> Model(name, path)  (storage is gone)
//      getVertices()/getFaces()       -> same
//      getPos()/getRot()/getScale()   -> same (now backed by uni::Transform)
//======================================================================

#include <cstddef>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../../uni-core/uni_log.h"
#include "../../uni-core/uni_math.h"
#include "../../uni-core/uni_vec.h"
#include "../uni-graphics/uni_3d.h"

namespace uni {

namespace detail {

inline bool parseObjIndex(std::string_view text, int& value) {
    if (text.empty()) return false;

    std::size_t i = 0;
    int sign = 1;
    if (text[0] == '-') {
        sign = -1;
        i = 1;
    } else if (text[0] == '+') {
        i = 1;
    }
    if (i >= text.size()) return false;

    long long number = 0;
    for (; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
        number = number * 10 + (text[i] - '0');
        if (number > 100000000) return false;
    }
    value = static_cast<int>(number) * sign;
    return true;
}

} // namespace detail

//======================================================================
//  parseObj / loadObj
//======================================================================
/// Parses OBJ text. Only `v` and `f` are used; `vn`, `vt`, `o`, `g`, `s`,
/// `usemtl`, `mtllib` and comments are skipped (they are not needed for
/// flat-shaded rendering, normals are recomputed).
inline bool parseObj(std::istream& input, Mesh& out, std::string* error = nullptr) {
    Mesh mesh;
    std::string line;
    int lineNumber = 0;
    int badFaces = 0;

    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();

        std::istringstream stream(line);
        std::string prefix;
        if (!(stream >> prefix)) continue;
        if (prefix[0] == '#') continue;

        if (prefix == "v") {
            Vec3f vertex;
            if (stream >> vertex.x >> vertex.y >> vertex.z) {
                mesh.vertices.push_back(vertex);
            } else {
                ++badFaces;
                log(LOG_WARNING, "obj: bad vertex on line ", lineNumber);
            }
        } else if (prefix == "f") {
            Face face;
            std::string token;
            while (stream >> token) {
                const std::size_t slash = token.find('/');
                const std::string_view indexText = slash == std::string::npos
                                                       ? std::string_view(token)
                                                       : std::string_view(token).substr(0, slash);

                int index = 0;
                if (!detail::parseObjIndex(indexText, index)) {
                    log(LOG_WARNING, "obj: bad face index '", token, "' on line ", lineNumber);
                    break;
                }
                if (index == 0) {
                    log(LOG_WARNING, "obj: index 0 is not valid, line ", lineNumber);
                    break;
                }

                const int resolved = index > 0 ? index - 1 : static_cast<int>(mesh.vertices.size()) + index;
                if (resolved < 0 || resolved >= static_cast<int>(mesh.vertices.size())) {
                    log(LOG_WARNING, "obj: face index out of range on line ", lineNumber);
                    break;
                }
                face.vertexIndices.push_back(resolved);
            }

            if (face.vertexIndices.size() >= 3) {
                mesh.faces.push_back(std::move(face));
            } else {
                ++badFaces;
                log(LOG_WARNING, "obj: face with fewer than 3 vertices skipped on line ", lineNumber);
            }
        } else if (prefix == "vn" || prefix == "vt" || prefix == "vp" || prefix == "o" || prefix == "g" ||
                   prefix == "s" || prefix == "usemtl" || prefix == "mtllib" || prefix == "l" || prefix == "p") {
            // intentionally ignored
        } else {
            log(LOG_DEBUG, "obj: unknown directive '", prefix, "' on line ", lineNumber);
        }
    }

    if (mesh.vertices.empty() || mesh.faces.empty()) {
        const std::string message = "obj: no usable geometry" +
                                    (badFaces > 0 ? " (" + std::to_string(badFaces) + " bad lines)" : std::string());
        if (error != nullptr) *error = message;
        log(LOG_ERROR, message);
        return false;
    }

    mesh.computeFaceNormals();
    out = std::move(mesh);
    return true;
}

/// Loads an OBJ file. Returns false and fills `error` when it cannot be read.
inline bool loadObj(const std::string& path, Mesh& out, std::string* error = nullptr) {
#if defined(UNI_NO_FILESYSTEM) && UNI_NO_FILESYSTEM
    if (error != nullptr) *error = "file system access disabled (UNI_NO_FILESYSTEM)";
    return false;
#endif

    std::ifstream file(path);
    if (!file.is_open()) {
        const std::string message = "obj: cannot open '" + path + "'";
        if (error != nullptr) *error = message;
        log(LOG_ERROR, message);
        return false;
    }

    if (!parseObj(file, out, error)) {
        if (error != nullptr && error->empty()) *error = "obj: parse failed for '" + path + "'";
        return false;
    }
    log(LOG_DEBUG, "obj: loaded ", out.vertices.size(), " vertices / ", out.faces.size(), " faces <- ", path);
    return true;
}

inline std::optional<Mesh> loadObj(const std::string& path) {
    Mesh mesh;
    if (!loadObj(path, mesh, nullptr)) return std::nullopt;
    return mesh;
}

//======================================================================
//  Model
//======================================================================
/// A mesh plus its local transform; a value type, safe to keep in containers.
class Model {
public:
    Model() = default;

    /// Name is derived from the file name.
    explicit Model(const std::string& path) { load(path); }

    Model(std::string name, std::string path) : m_name(std::move(name)), m_path(std::move(path)) { load(m_path); }

    bool load(const std::string& path) {
        m_path = path;
        if (m_name.empty()) {
            const std::size_t slash = path.find_last_of("/\\");
            const std::size_t start = slash == std::string::npos ? 0 : slash + 1;
            const std::size_t dot = path.find_last_of('.');
            m_name = path.substr(start, (dot == std::string::npos || dot < start) ? std::string::npos : dot - start);
        }

        Mesh mesh;
        std::string error;
        m_loaded = loadObj(path, mesh, &error);
        if (!m_loaded) {
            m_error = error;
            return false;
        }
        m_mesh = std::move(mesh);
        return true;
    }

    bool loadFromText(std::string_view text) {
        std::istringstream stream{ std::string(text) };
        Mesh mesh;
        std::string error;
        m_loaded = parseObj(stream, mesh, &error);
        if (!m_loaded) {
            m_error = error;
            return false;
        }
        m_mesh = std::move(mesh);
        return true;
    }

    bool valid() const { return m_loaded && !m_mesh.empty(); }
    const std::string& error() const { return m_error; }
    const std::string& name() const { return m_name; }
    const std::string& path() const { return m_path; }

    const Mesh& mesh() const { return m_mesh; }
    Mesh& mesh() { return m_mesh; }

    // Legacy accessors
    const std::vector<Vec3f>& getVertices() const { return m_mesh.vertices; }
    const std::vector<Face>& getFaces() const { return m_mesh.faces; }

    Transform& transform() { return m_transform; }
    const Transform& transform() const { return m_transform; }

    Vec3f& getPos() { return m_transform.position; }
    Vec3f& getRot() { return m_transform.rotation; }
    Vec3f& getScale() { return m_transform.scale; }

    Bounds bounds() const { return m_mesh.bounds(); }

    void computeNormals() { m_mesh.computeFaceNormals(); }

private:
    std::string m_name;
    std::string m_path;
    std::string m_error;
    Mesh m_mesh;
    Transform m_transform;
    bool m_loaded = false;
};

} // namespace uni
