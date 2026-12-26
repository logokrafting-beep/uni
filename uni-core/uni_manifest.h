#pragma once
//======================================================================
//  uni/uni-core/uni_manifest.h -- backend independent asset manifest
//----------------------------------------------------------------------
//  Both backends used to parse an asset manifest, each with its own
//  copy of the trimming/parsing/duplicate logic:
//      uni-ray/assets-manager/uniray_resources.cpp  (text/tex/fnt/sfx/mic)
//      TODO/uni-renderer-png-sfml/uni.h             (tex/sfx/mic/mdl, std::any storage)
//  The manifest syntax lives here once; the backends only turn entries
//  into their own resources (raylib Texture2D, sf::Texture, ...).
//
//  Manifest format (one entry per line, '#' starts a comment):
//      tex  player_idle  assets/player_idle.png
//      fnt  ui_default   assets/ui.ttf
//      sfx  hit          assets/hit.ogg
//      mic  theme        assets/theme.ogg
//      mdl  crate        assets/crate.obj
//      shd  bloom        assets/bloom.glsl
//  Unknown tags are kept as AssetType::Other, so a manifest written for
//  a future asset type still loads.
//======================================================================

#include <cctype>
#include <cstddef>
#include <fstream>
#include <istream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "uni_log.h"
#include "uni_meta.h"

namespace uni {

//======================================================================
//  Types
//======================================================================
enum class AssetType {
    Unknown = 0,
    Texture,
    Font,
    Sound,
    Music,
    Model,
    Shader,
    Other
};

/// The three-letter tag used in the manifest ("" for Unknown).
inline const char* assetTypeTag(AssetType type) {
    switch (type) {
    case AssetType::Texture: return "tex";
    case AssetType::Font: return "fnt";
    case AssetType::Sound: return "sfx";
    case AssetType::Music: return "mic";
    case AssetType::Model: return "mdl";
    case AssetType::Shader: return "shd";
    case AssetType::Other: return "???";
    case AssetType::Unknown: return "";
    }
    return "";
}

inline AssetType assetTypeFromTag(std::string_view tag) {
    if (tag == "tex") return AssetType::Texture;
    if (tag == "fnt") return AssetType::Font;
    if (tag == "sfx") return AssetType::Sound;
    if (tag == "mic") return AssetType::Music;
    if (tag == "mdl") return AssetType::Model;
    if (tag == "shd") return AssetType::Shader;
    return AssetType::Other;
}

struct AssetEntry {
    AssetType type = AssetType::Unknown;
    std::string name;
    std::string path;
    int line = 0;
};

/// Trim ASCII whitespace from both ends.
inline std::string trim(std::string_view text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return std::string(text.substr(begin, end - begin));
}

//======================================================================
//  AssetManifest
//======================================================================
class AssetManifest {
public:
    /// Reads `path`. Returns false (and sets error()) when it cannot be opened.
    bool loadFromFile(const std::string& path) {
        m_entries.clear();
        m_error.clear();

#if defined(UNI_NO_FILESYSTEM) && UNI_NO_FILESYSTEM
        m_error = "file system access disabled (UNI_NO_FILESYSTEM)";
        log(LOG_ERROR, "manifest: ", m_error);
        return false;
#endif

        std::ifstream file(path);
        if (!file.is_open()) {
            m_error = "cannot open manifest: " + path;
            log(LOG_ERROR, m_error);
            return false;
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        const bool ok = parse(buffer.str(), path);
        m_source = path;
        return ok;
    }

    /// Parses manifest text. `sourceName` only appears in diagnostics.
    bool parse(std::string_view text, std::string_view sourceName = "<memory>") {
        m_entries.clear();
        m_error.clear();

        std::size_t start = 0;
        int lineNumber = 0;
        while (start <= text.size()) {
            std::size_t end = text.find('\n', start);
            if (end == std::string_view::npos) end = text.size();
            const std::string line = trim(text.substr(start, end - start));
            ++lineNumber;

            if (!line.empty() && line[0] != '#') {
                std::istringstream stream(line);
                std::string tag;
                std::string name;
                std::string assetPath;
                if (!(stream >> tag >> name >> assetPath)) {
                    m_error = "line " + std::to_string(lineNumber) + ": expected `<type> <name> <path>`";
                    log(LOG_WARNING, "manifest ", sourceName, ": ", m_error, " -> '", line, "'");
                } else {
                    AssetEntry entry;
                    entry.type = assetTypeFromTag(tag);
                    entry.name = name;
                    entry.path = assetPath;
                    entry.line = lineNumber;

                    if (entry.type == AssetType::Other) {
                        log(LOG_WARNING, "manifest ", sourceName, ": unknown asset tag '", tag,
                            "' on line ", lineNumber, " (kept as Other)");
                    }

                    if (contains(entry.name, entry.type)) {
                        log(LOG_WARNING, "manifest ", sourceName, ": duplicate ", assetTypeTag(entry.type), " '",
                            entry.name, "' on line ", lineNumber, " -> skipped");
                    } else {
                        m_entries.push_back(std::move(entry));
                    }
                }
            }

            if (end == text.size()) break;
            start = end + 1;
        }

        return true;
    }

    const std::vector<AssetEntry>& entries() const { return m_entries; }
    const std::string& source() const { return m_source; }
    const std::string& error() const { return m_error; }
    std::size_t size() const { return m_entries.size(); }
    bool empty() const { return m_entries.empty(); }
    void clear() { m_entries.clear(); m_error.clear(); }

    std::vector<AssetEntry> byType(AssetType type) const {
        std::vector<AssetEntry> out;
        for (const AssetEntry& entry : m_entries) {
            if (entry.type == type) out.push_back(entry);
        }
        return out;
    }

    /// First entry with this name; when `type` is not Unknown the type must match too.
    const AssetEntry* find(std::string_view name, AssetType type = AssetType::Unknown) const {
        for (const AssetEntry& entry : m_entries) {
            if (entry.name == name && (type == AssetType::Unknown || entry.type == type)) return &entry;
        }
        return nullptr;
    }

    bool contains(std::string_view name, AssetType type = AssetType::Unknown) const {
        return find(name, type) != nullptr;
    }

    std::vector<std::string> names() const {
        std::vector<std::string> out;
        out.reserve(m_entries.size());
        for (const AssetEntry& entry : m_entries) out.push_back(entry.name);
        return out;
    }

    /// "tex:player_idle" style dump, handy for debug overlays.
    std::vector<std::string> taggedNames() const {
        std::vector<std::string> out;
        out.reserve(m_entries.size());
        for (const AssetEntry& entry : m_entries) {
            out.push_back(std::string(assetTypeTag(entry.type)) + ":" + entry.name);
        }
        return out;
    }

private:
    std::vector<AssetEntry> m_entries;
    std::string m_source;
    std::string m_error;
};

} // namespace uni
