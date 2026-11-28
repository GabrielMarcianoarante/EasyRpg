#pragma once

#include "EasyRPG/Math.hpp"

namespace easyrpg
{
/// Camera 2D: ponto do mundo no centro da tela e fator de ampliacao.
struct Camera
{
    Vec2  center;
    float zoom = 1.f; ///< 2 = cada pixel do mundo ocupa 2x2 na tela.
};
} // namespace easyrpg
