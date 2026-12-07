#include "EasyRPG/ResourceManager.hpp"
#include "EasyRPG/Error.hpp"

#include "Core/src/Paths.hpp"
#include "Resources/src/ResourceAccess.hpp"

#include <unordered_map>

namespace easyrpg
{
struct ResourceManager::Impl
{
    std::string root = ".";
    // Chave: caminho completo normalizado. Ponteiro nulo = falha conhecida.
    std::unordered_map<std::string, std::unique_ptr<sf::Texture>> textures;

    // Carrega se necessario; lanca Error na primeira tentativa que falhar.
    sf::Texture& load(const std::string& full)
    {
        const auto it = textures.find(full);
        if (it != textures.end() && it->second)
            return *it->second;

        // Lemos os bytes nos mesmos para que caminhos Unicode funcionem em qualquer sistema.
        const std::string bytes = detail::readFile(detail::fromUtf8(full));
        auto              texture = std::make_unique<sf::Texture>();
        if (bytes.empty() || !texture->loadFromMemory(bytes.data(), bytes.size()))
            throw Error("Imagem invalida ou nao suportada: " + full);
        // pixel art sem borrao; so os quadros do video (intro_f*.jpg) sao suavizados ao ampliar
        texture->setSmooth(full.find("intro_f") != std::string::npos);

        auto& slot = textures[full];
        slot = std::move(texture);
        return *slot;
    }
};

ResourceManager::ResourceManager() : m_impl(std::make_unique<Impl>()) {}
ResourceManager::~ResourceManager() = default;

void ResourceManager::setRoot(const std::string& directory)
{
    m_impl->root = directory.empty() ? "." : directory;
    clear();
}

const std::string& ResourceManager::root() const { return m_impl->root; }

std::string ResourceManager::resolve(const std::string& path) const
{
    auto p = detail::fromUtf8(path);
    if (p.is_relative())
        p = detail::fromUtf8(m_impl->root) / p;
    return detail::toUtf8(p.lexically_normal());
}

TextureInfo ResourceManager::loadTexture(const std::string& path)
{
    if (path.empty())
        throw Error("Caminho de textura vazio");
    const sf::Vector2u size = m_impl->load(resolve(path)).getSize();
    return {size.x, size.y};
}

bool ResourceManager::isLoaded(const std::string& path) const
{
    const auto it = m_impl->textures.find(resolve(path));
    return it != m_impl->textures.end() && it->second != nullptr;
}

std::size_t ResourceManager::textureCount() const
{
    std::size_t count = 0;
    for (const auto& entry : m_impl->textures)
        if (entry.second)
            ++count;
    return count;
}

void ResourceManager::unload(const std::string& path) { m_impl->textures.erase(resolve(path)); }
void ResourceManager::clear() { m_impl->textures.clear(); }

const sf::Texture* detail::ResourceAccess::texture(ResourceManager& resources, const std::string& path)
{
    if (path.empty())
        return nullptr;
    const std::string full = resources.resolve(path);
    auto&             cache = resources.m_impl->textures;
    const auto        it = cache.find(full);
    if (it != cache.end())
        return it->second.get();
    try
    {
        return &resources.m_impl->load(full);
    }
    catch (const Error&)
    {
        cache[full] = nullptr;
        return nullptr;
    }
}
} // namespace easyrpg
