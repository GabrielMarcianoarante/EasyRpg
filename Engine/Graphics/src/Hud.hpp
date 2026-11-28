#pragma once

#include "EasyRPG/Canvas.hpp"
#include "EasyRPG/Inventory.hpp"
#include "EasyRPG/UiState.hpp"
#include "EasyRPG/ResourceManager.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <map>
#include <string>
#include <utility>

namespace easyrpg::detail
{
/// Desenha mochila e mensagem em coordenadas de tela (0,0 = canto da area logica).
/// 'target' ja deve estar com uma view do tamanho 'logical'.
void drawHud(sf::RenderTarget& target, Vec2 logical, const Inventory& inventory, const std::string& message,
             const std::pair<std::string, std::string>* dialogue, ResourceManager& resources);
/// Textos, barras e menu de escolha (ask).
void drawUi(sf::RenderTarget& target, Vec2 logical, const std::map<std::string, HudText>& texts,
            const std::map<std::string, HudBar>& bars, const Choice& choice);
/// Desenha os comandos do Canvas (menus e interfaces dos scripts), por cima de tudo.
void drawCanvas(sf::RenderTarget& target, const Canvas& canvas, ResourceManager& resources);
} // namespace easyrpg::detail
