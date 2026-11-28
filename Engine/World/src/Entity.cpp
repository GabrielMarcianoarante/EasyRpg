#include "EasyRPG/Entity.hpp"
#include "EasyRPG/Error.hpp"

#include <algorithm>
#include <cmath>

namespace easyrpg
{
namespace
{
// Limite muito acima de qualquer mapa 2D; evita NaN, infinito e overflow nos calculos.
constexpr float kLimit = 1.0e7f;

void requireValid(float value, const char* what)
{
    if (!std::isfinite(value) || std::fabs(value) > kLimit)
        throw Error(std::string("Valor numerico invalido em ") + what);
}

void requireValid(Vec2 v, const char* what)
{
    requireValid(v.x, what);
    requireValid(v.y, what);
}
} // namespace

Entity::Entity(World& world, EntityId id, std::string name) : m_world(&world), m_id(id), m_name(std::move(name))
{
}

void Entity::setPosition(Vec2 position)
{
    requireValid(position, "position");
    m_position = position;
}

void Entity::setScale(Vec2 scale)
{
    requireValid(scale, "scale");
    m_scale = scale;
}

void Entity::setRotation(float degrees)
{
    requireValid(degrees, "rotation");
    m_rotation = degrees;
}

void Entity::setCollider(const Collider& collider)
{
    requireValid(collider.offset, "collider.offset");
    requireValid(collider.size, "collider.size");
    if (collider.size.x < 0.f || collider.size.y < 0.f)
        throw Error("O tamanho do colisor nao pode ser negativo");
    m_collider = collider;
}

Rect Entity::bounds() const
{
    const float x1 = m_collider.offset.x * m_scale.x;
    const float y1 = m_collider.offset.y * m_scale.y;
    const float x2 = (m_collider.offset.x + m_collider.size.x) * m_scale.x;
    const float y2 = (m_collider.offset.y + m_collider.size.y) * m_scale.y;
    return {m_position.x + std::min(x1, x2),
            m_position.y + std::min(y1, y2),
            std::fabs(x2 - x1),
            std::fabs(y2 - y1)};
}
} // namespace easyrpg
