#pragma once

#include <cstddef>
#include <memory>
#include <string>

namespace easyrpg
{
namespace detail
{
struct ResourceAccess;
}

struct TextureInfo
{
    unsigned width = 0;
    unsigned height = 0;
};

/// Carrega cada textura uma unica vez e a reutiliza.
/// Caminhos sao UTF-8; os relativos partem de root().
class ResourceManager
{
public:
    ResourceManager();
    ~ResourceManager();
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    /// Trocar a pasta raiz esvazia o cache.
    void setRoot(const std::string& directory);
    const std::string& root() const;

    /// Caminho completo correspondente.
    std::string resolve(const std::string& path) const;

    /// Carrega (ou devolve do cache). Lanca Error com o caminho completo em caso de falha.
    TextureInfo loadTexture(const std::string& path);

    bool        isLoaded(const std::string& path) const;
    std::size_t textureCount() const;

    /// Esquece uma textura; sera relida do disco no proximo uso.
    void unload(const std::string& path);
    void clear();

private:
    friend struct detail::ResourceAccess;
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
} // namespace easyrpg
