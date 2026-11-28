#pragma once

#include "EasyRPG/ResourceManager.hpp"

#include <SFML/Graphics/Texture.hpp>

namespace easyrpg::detail
{
/// Ponte interna (renderizador e editor) para o objeto SFML.
struct ResourceAccess
{
    /// nullptr se a imagem nao puder ser carregada. Falhas ficam em cache para nao
    /// reler o disco a cada quadro; unload()/clear() permitem tentar de novo.
    static const sf::Texture* texture(ResourceManager& resources, const std::string& path);
};
} // namespace easyrpg::detail
