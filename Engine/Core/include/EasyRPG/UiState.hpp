#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace easyrpg
{
struct UiColor
{
    std::uint8_t r = 255, g = 255, b = 255, a = 255;
};

/// Texto fixo na tela (vida, pontos...). Posicao em pixels da area do jogo.
struct HudText
{
    std::string text;
    float       x = 0.f, y = 0.f;
    UiColor     color;
};

/// Barra fixa na tela (vida, energia...). fraction vai de 0 a 1.
struct HudBar
{
    float   x = 0.f, y = 0.f, width = 60.f, fraction = 1.f;
    UiColor color{80, 200, 80, 255};
};

/// Menu de escolha aberto por ask().
struct Choice
{
    std::string              prompt;
    std::vector<std::string> options;
    int                      cursor = 0;
    bool                     open = false;
};
} // namespace easyrpg
