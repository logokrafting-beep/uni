#pragma once
//======================================================================
//  uni/uni-ray/assets-manager/uniray_resources.h -- raylib asset manager
//----------------------------------------------------------------------
//  This used to be a header + .cpp pair (uniray_resources.cpp) which broke
//  the header-only promise of the library. It is now a single header.
//
//  Merged from the two competing managers:
//      the raylib one   typed maps, raylib loaders, duplicate warnings
//      the stb/sfml one std::any storage, parsed the manifest itself
//  The manifest parser is shared (uni-core/uni_manifest.h); this class
//  only turns entries into raylib resources.
//
//  Naming: the whole library uses camelCase now, so the old
//  LoadFromManifest()/GetTexture() spellings became loadFromManifest()/
//  getTexture(). See README.md for the full mapping.
//======================================================================

#include <raylib.h>

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../uni-core/uni_log.h"
#include "../../uni-core/uni_manifest.h"

namespace uni {
namespace ray {

class AssetsManager {
public:
    AssetsManager() = default;

    explicit AssetsManager(const std::string& manifestPath) { loadFromManifest(manifestPath); }

    ~AssetsManager() { unloadAll(); }

    // Owns GPU/audio handles: no copying.
    AssetsManager(const AssetsManager&) = delete;
    AssetsManager& operator=(const AssetsManager&) = delete;

    //==================================================================
    //  Manifest
    //==================================================================
    /// Loads every entry of the manifest. Returns the number of assets loaded.
    /// Missing files are reported, not fatal.
    int loadFromManifest(const std::string& manifestPath) {
        if (!m_manifest.loadFromFile(manifestPath)) return 0;

        int loaded = 0;
        int skipped = 0;
        for (const AssetEntry& entry : m_manifest.entries()) {
            bool ok = false;
            switch (entry.type) {
            case AssetType::Texture: ok = loadTexture(entry.name, entry.path); break;
            case AssetType::Font: ok = loadFont(entry.name, entry.path); break;
            case AssetType::Sound: ok = loadSound(entry.name, entry.path); break;
            case AssetType::Music: ok = loadMusic(entry.name, entry.path); break;
            case AssetType::Model:
            case AssetType::Shader:
            case AssetType::Other:
            case AssetType::Unknown:
                log(LOG_WARNING, "ray::AssetsManager: '", entry.name, "' (", assetTypeTag(entry.type),
                    ") is not handled here -> skipped (raylib loads models itself)");
                ++skipped;
                continue;
            }
            if (ok) ++loaded;
        }

        log(LOG_INFO, "ray::AssetsManager: loaded ", loaded, " of ", m_manifest.size(), " assets (", skipped,
            " skipped) from ", manifestPath);
        return loaded;
    }

    const AssetManifest& manifest() const { return m_manifest; }

    //==================================================================
    //  Manual loading
    //==================================================================
    bool loadTexture(const std::string& name, const std::string& path) {
        Texture2D texture = ::LoadTexture(path.c_str());
        if (!::IsTextureValid(texture)) {
            log(LOG_ERROR, "ray::AssetsManager: cannot load texture '", name, "' from '", path, "'");
            return false;
        }
        replace(m_textures, name, texture, [](Texture2D& old) { ::UnloadTexture(old); });
        log(LOG_DEBUG, "ray::AssetsManager: texture '", name, "' <- ", path);
        return true;
    }

    bool loadFont(const std::string& name, const std::string& path, int fontSize = 72) {
        Font font = ::LoadFontEx(path.c_str(), fontSize, nullptr, 0);
        if (!::IsFontValid(font)) {
            log(LOG_ERROR, "ray::AssetsManager: cannot load font '", name, "' from '", path, "'");
            return false;
        }
        replace(m_fonts, name, font, [](Font& old) { ::UnloadFont(old); });
        log(LOG_DEBUG, "ray::AssetsManager: font '", name, "' <- ", path);
        return true;
    }

    bool loadSound(const std::string& name, const std::string& path) {
        Sound sound = ::LoadSound(path.c_str());
        if (!::IsSoundValid(sound)) {
            log(LOG_ERROR, "ray::AssetsManager: cannot load sound '", name, "' from '", path, "'");
            return false;
        }
        replace(m_sounds, name, sound, [](Sound& old) { ::UnloadSound(old); });
        log(LOG_DEBUG, "ray::AssetsManager: sound '", name, "' <- ", path);
        return true;
    }

    bool loadMusic(const std::string& name, const std::string& path) {
        Music music = ::LoadMusicStream(path.c_str());
        if (!::IsMusicValid(music)) {
            log(LOG_ERROR, "ray::AssetsManager: cannot load music '", name, "' from '", path, "'");
            return false;
        }
        replace(m_music, name, music, [](Music& old) { ::UnloadMusicStream(old); });
        log(LOG_DEBUG, "ray::AssetsManager: music '", name, "' <- ", path);
        return true;
    }

    //==================================================================
    //  Access (nullptr when the name is unknown)
    //==================================================================
    Texture2D* getTexture(const std::string& name) { return find(m_textures, name); }
    const Texture2D* getTexture(const std::string& name) const { return find(m_textures, name); }

    Font* getFont(const std::string& name) { return find(m_fonts, name); }
    const Font* getFont(const std::string& name) const { return find(m_fonts, name); }

    Sound* getSound(const std::string& name) { return find(m_sounds, name); }
    const Sound* getSound(const std::string& name) const { return find(m_sounds, name); }

    Music* getMusic(const std::string& name) { return find(m_music, name); }
    const Music* getMusic(const std::string& name) const { return find(m_music, name); }

    bool hasTexture(const std::string& name) const { return m_textures.find(name) != m_textures.end(); }
    bool hasFont(const std::string& name) const { return m_fonts.find(name) != m_fonts.end(); }
    bool hasSound(const std::string& name) const { return m_sounds.find(name) != m_sounds.end(); }
    bool hasMusic(const std::string& name) const { return m_music.find(name) != m_music.end(); }

    std::size_t size() const { return m_textures.size() + m_fonts.size() + m_sounds.size() + m_music.size(); }

    /// "tex:player", "sfx:hit", ... for debug overlays.
    std::vector<std::string> names() const {
        std::vector<std::string> out;
        out.reserve(size());
        for (const auto& pair : m_textures) out.push_back("tex:" + pair.first);
        for (const auto& pair : m_fonts) out.push_back("fnt:" + pair.first);
        for (const auto& pair : m_sounds) out.push_back("sfx:" + pair.first);
        for (const auto& pair : m_music) out.push_back("mic:" + pair.first);
        return out;
    }

    //==================================================================
    //  Cleanup
    //==================================================================
    void unloadAll() {
        for (auto& pair : m_textures) ::UnloadTexture(pair.second);
        for (auto& pair : m_fonts) ::UnloadFont(pair.second);
        for (auto& pair : m_sounds) ::UnloadSound(pair.second);
        for (auto& pair : m_music) ::UnloadMusicStream(pair.second);

        if (!m_textures.empty() || !m_fonts.empty() || !m_sounds.empty() || !m_music.empty()) {
            log(LOG_INFO, "ray::AssetsManager: unloaded");
        }

        m_textures.clear();
        m_fonts.clear();
        m_sounds.clear();
        m_music.clear();
    }

    /// Explicit leak check for the destructor (raylib warns about unloaded
    /// resources at shutdown).
    bool emptyResources() const { return size() == 0; }

private:
    template <typename T>
    static T* find(std::unordered_map<std::string, T>& map, const std::string& name) {
        const auto it = map.find(name);
        return it == map.end() ? nullptr : &it->second;
    }

    template <typename T>
    static const T* find(const std::unordered_map<std::string, T>& map, const std::string& name) {
        const auto it = map.find(name);
        return it == map.end() ? nullptr : &it->second;
    }

    template <typename T, typename Unloader>
    static void replace(std::unordered_map<std::string, T>& map, const std::string& name, T value, Unloader unload) {
        const auto it = map.find(name);
        if (it != map.end()) {
            log(LOG_WARNING, "ray::AssetsManager: replacing already loaded '", name, "'");
            unload(it->second);
            it->second = value;
            return;
        }
        map.emplace(name, value);
    }

    AssetManifest m_manifest;
    std::unordered_map<std::string, Texture2D> m_textures;
    std::unordered_map<std::string, Font> m_fonts;
    std::unordered_map<std::string, Sound> m_sounds;
    std::unordered_map<std::string, Music> m_music;
};

} // namespace ray
} // namespace uni
