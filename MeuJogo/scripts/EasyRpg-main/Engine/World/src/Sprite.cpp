#include "EasyRPG/Sprite.hpp"
#include "EasyRPG/Error.hpp"

namespace easyrpg
{
Entity& Sprite::entity() const
{
    // O unico dono forte e o World, entao o ponteiro continua valido apos o lock.
    const auto locked = m_entity.lock();
    if (!locked)
        throw Error("Sprite invalido: a entidade foi destruida ou a cena foi recarregada");
    return *locked;
}

MoveResult Sprite::moveAndCollide(Vec2 delta)
{
    Entity& e = entity();
    return e.world().moveAndCollide(e, delta);
}

void Sprite::enableCollider(bool solid)
{
    Collider c = entity().collider();
    c.enabled = true;
    c.solid = solid;
    entity().setCollider(c);
}

void Sprite::setCollider(Vec2 offset, Vec2 size, bool solid)
{
    entity().setCollider({true, solid, offset, size});
}

bool Sprite::collidesWith(const Sprite& other) const
{
    const Entity& a = entity();
    const Entity& b = other.entity();
    return &a != &b && &a.world() == &b.world() && a.collider().enabled && b.collider().enabled &&
           a.bounds().intersects(b.bounds());
}

void Sprite::destroy()
{
    if (const auto locked = m_entity.lock())
    {
        World&         world = locked->world();
        const EntityId id = locked->id();
        world.destroy(id);
    }
    m_entity.reset();
}
} // namespace easyrpg
