#pragma once
//======================================================================
//  uni/uni-render/uni-sfml/uni_sfml_assets.h -- SFML asset manager
//----------------------------------------------------------------------
//  The SFML path previously had an AssetsManager (in the stb/TODO branch)
//  that stored everything in std::any and parsed the manifest itself,
//  while raylib had a second, better manager. Now:
//    * manifest parsing is shared (uni-core/uni_manifest.h)
//    * this manager loads into strongly typed SFML resources
//    * names/paths match the raylib manager, so assets work on both
//
//  Manifest tags understood here: tex, fnt, sfx, mic.
//  mdl/shd entries are reported and skipped (SFML has no OBJ model type).
//======================================================================

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../uni-core/uni_log.h"
#include "../../uni-core/uni_manifest.h"

namespace uni {
namespace sfml {

class AssetsManager {
public:
    AssetsManager() = default;

    explicit AssetsManager(const std::string& manifestPath) { loadFromFile(manifestPath); }

    ~AssetsManager() = default;

    AssetsManager(const AssetsManager&) = delete;
    AssetsManager& operator=(const AssetsManager&) = delete;

    // --- manifest ---
    /// Parses the manifest and loads every entry it understands.
    bool loadFromFile(const std::string& manifestPath) {
        if (!m_manifest.loadFromFile(manifestPath)) return false;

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
                log(LOG_WARNING, "sfml::AssetsManager: '", entry.name, "' (", assetTypeTag(entry.type),
                    ") is not supported by the SFML backend -> skipped");
                ++skipped;
                continue;
            }
            if (ok) ++loaded;
        }

        log(LOG_INFO, "sfml::AssetsManager: loaded ", loaded, " of ", m_manifest.size(), " assets (",
            skipped, " skipped) from ", manifestPath);
        return true;
    }

    // --- manual loading ---
    bool loadTexture(const std::string& name, const std::string& path) {
        ::sf::Texture texture;
        if (!texture.loadFromFile(path)) {
            log(LOG_ERROR, "sfml::AssetsManager: cannot load texture '", name, "' from '", path, "'");
            return false;
        }
        m_textures.insert_or_assign(name, std::move(texture));
        log(LOG_DEBUG, "sfml::AssetsManager: texture '", name, "' <- ", path);
        return true;
    }

    bool loadFont(const std::string& name, const std::string& path) {
        ::sf::Font font;
        if (!font.openFromFile(path)) {
            log(LOG_ERROR, "sfml::AssetsManager: cannot load font '", name, "' from '", path, "'");
            return false;
        }
        m_fonts.insert_or_assign(name, std::move(font));
        log(LOG_DEBUG, "sfml::AssetsManager: font '", name, "' <- ", path);
        return true;
    }

    bool loadSound(const std::string& name, const std::string& path) {
        ::sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(path)) {
            log(LOG_ERROR, "sfml::AssetsManager: cannot load sound '", name, "' from '", path, "'");
            return false;
        }
        m_sounds.insert_or_assign(name, std::move(buffer));
        log(LOG_DEBUG, "sfml::AssetsManager: sound '", name, "' <- ", path);
        return true;
    }

    bool loadMusic(const std::string& name, const std::string& path) {
        auto music = std::make_unique<::sf::Music>();
        if (!music->openFromFile(path)) {
            log(LOG_ERROR, "sfml::AssetsManager: cannot load music '", name, "' from '", path, "'");
            return false;
        }
        m_music.insert_or_assign(name, std::move(music));
        log(LOG_DEBUG, "sfml::AssetsManager: music '", name, "' <- ", path);
        return true;
    }

    // --- access ---
    const ::sf::Texture* texture(const std::string& name) const {
        const auto it = m_textures.find(name);
        return it == m_textures.end() ? nullptr : &it->second;
    }
    const ::sf::Font* font(const std::string& name) const {
        const auto it = m_fonts.find(name);
        return it == m_fonts.end() ? nullptr : &it->second;
    }
    const ::sf::SoundBuffer* sound(const std::string& name) const {
        const auto it = m_sounds.find(name);
        return it == m_sounds.end() ? nullptr : &it->second;
    }
    ::sf::Music* music(const std::string& name) {
        const auto it = m_music.find(name);
        return it == m_music.end() ? nullptr : it->second.get();
    }

    bool hasTexture(const std::string& name) const { return m_textures.find(name) != m_textures.end(); }
    bool hasFont(const std::string& name) const { return m_fonts.find(name) != m_fonts.end(); }
    bool hasSound(const std::string& name) const { return m_sounds.find(name) != m_sounds.end(); }
    bool hasMusic(const std::string& name) const { return m_music.find(name) != m_music.end(); }

    /// "tex:player" style list of everything that is currently loaded.
    std::vector<std::string> names() const {
        std::vector<std::string> out;
        out.reserve(m_textures.size() + m_fonts.size() + m_sounds.size() + m_music.size());
        for (const auto& pair : m_textures) out.push_back("tex:" + pair.first);
        for (const auto& pair : m_fonts) out.push_back("fnt:" + pair.first);
        for (const auto& pair : m_sounds) out.push_back("sfx:" + pair.first);
        for (const auto& pair : m_music) out.push_back("mic:" + pair.first);
        return out;
    }

    std::size_t size() const { return m_textures.size() + m_fonts.size() + m_sounds.size() + m_music.size(); }

    const AssetManifest& manifest() const { return m_manifest; }

    void unloadAll() {
        m_textures.clear();
        m_fonts.clear();
        m_sounds.clear();
        m_music.clear();
        log(LOG_INFO, "sfml::AssetsManager: unloaded");
    }

private:
    AssetManifest m_manifest;
    std::unordered_map<std::string, ::sf::Texture> m_textures;
    std::unordered_map<std::string, ::sf::Font> m_fonts;
    std::unordered_map<std::string, ::sf::SoundBuffer> m_sounds;
    std::unordered_map<std::string, std::unique_ptr<::sf::Music>> m_music;
};

} // namespace sfml
} // namespace uni
