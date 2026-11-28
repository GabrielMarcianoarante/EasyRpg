#pragma once

#include "EasyRPG/ResourceManager.hpp"
#include "EasyRPG/World.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

namespace easyrpg::detail
{
/// Desenha o mundo usando a view atual do alvo. Compartilhado por jogo e editor.
/// Imagem que nao pode ser carregada vira um retangulo magenta do tamanho do colisor.
void drawWorld(sf::RenderTarget& target, const World& world, ResourceManager& resources);

/// Tamanho da imagem em pixels, sem escala. Usa o tamanho do colisor se nao houver textura.
Vec2 visualSize(const Entity& entity, ResourceManager& resources);

/// Centro ajustado para a grade de pixels da tela (evita tremulacao em pixel art).
Vec2 snapToPixel(Vec2 center, Vec2 viewPixels, float zoom);
} // namespace easyrpg::detail
