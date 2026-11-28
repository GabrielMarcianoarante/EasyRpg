#include "EasyRPG/World.hpp"
#include "EasyRPG/Error.hpp"

#include <algorithm>
#include <cmath>

namespace easyrpg
{
namespace
{
// Tolerancia para erros de arredondamento de float em bordas encostadas.
constexpr float    kSkin = 0.001f;
constexpr EntityId kMaxId = 1'000'000'000'000ULL;

enum class Axis { X, Y };

// Reduz 'delta' (um unico eixo) ate a borda do primeiro obstaculo no caminho.
float sweep(const Rect& mover, float delta, Axis axis, const std::vector<Rect>& obstacles, bool& blocked)
{
    if (delta == 0.f)
        return 0.f;

    const bool  horizontal = axis == Axis::X;
    const float start = horizontal ? mover.x : mover.y;
    const float end = horizontal ? mover.right() : mover.bottom();
    const float crossStart = horizontal ? mover.y : mover.x;
    const float crossEnd = horizontal ? mover.bottom() : mover.right();

    for (const Rect& o : obstacles)
    {
        const float oStart = horizontal ? o.x : o.y;
        const float oEnd = horizontal ? o.right() : o.bottom();
        const float oCrossStart = horizontal ? o.y : o.x;
        const float oCrossEnd = horizontal ? o.bottom() : o.right();

        if (crossEnd <= oCrossStart + kSkin || crossStart >= oCrossEnd - kSkin)
            continue; // fora do corredor de movimento

        // Quem ja esta sobreposto nao bloqueia: assim a entidade consegue sair.
        if (delta > 0.f && oStart >= end - kSkin)
        {
            const float gap = std::max(0.f, oStart - end);
            if (gap < delta)
            {
                delta = gap;
                blocked = true;
            }
        }
        else if (delta < 0.f && oEnd <= start + kSkin)
        {
            const float gap = std::min(0.f, oEnd - start);
            if (gap > delta)
            {
                delta = gap;
                blocked = true;
            }
        }
    }
    return delta;
}
} // namespace

Entity& World::createEntity(const std::string& name)
{
    return createEntityWithId(m_nextId, name);
}

Entity& World::createEntityWithId(EntityId id, const std::string& name)
{
    if (id == 0 || id > kMaxId)
        throw Error("Id de entidade invalido: " + std::to_string(id));
    if (find(id))
        throw Error("Id de entidade repetido: " + std::to_string(id));

    // new explicito porque o construtor de Entity e privado.
    m_entities.push_back(std::shared_ptr<Entity>(new Entity(*this, id, name)));
    m_nextId = std::max(m_nextId, id + 1);
    return *m_entities.back();
}

Entity* World::duplicate(EntityId id)
{
    const Entity* source = find(id);
    if (!source)
        return nullptr;

    Entity& copy = createEntity(source->m_name);
    // 'source' continua valido: o vetor guarda ponteiros, as entidades nao se movem.
    copy.m_texture = source->m_texture;
    copy.m_script = source->m_script;
    copy.m_position = source->m_position;
    copy.m_scale = source->m_scale;
    copy.m_rotation = source->m_rotation;
    copy.m_layer = source->m_layer;
    copy.m_visible = source->m_visible;
    copy.m_collider = source->m_collider;
    return &copy;
}

bool World::destroy(EntityId id)
{
    const auto it = std::find_if(m_entities.begin(), m_entities.end(),
                                 [id](const auto& e) { return e->id() == id; });
    if (it == m_entities.end())
        return false;
    m_entities.erase(it);
    return true;
}

void World::clear()
{
    m_entities.clear();
    m_tilemaps.clear();
}

Tilemap* World::findTilemap(const std::string& name)
{
    for (auto& t : m_tilemaps)
        if (t.name == name)
            return &t;
    return nullptr;
}

Entity* World::find(EntityId id)
{
    for (const auto& e : m_entities)
        if (e->id() == id)
            return e.get();
    return nullptr;
}

const Entity* World::find(EntityId id) const
{
    return const_cast<World*>(this)->find(id);
}

Entity* World::findByName(const std::string& name)
{
    for (const auto& e : m_entities)
        if (e->name() == name)
            return e.get();
    return nullptr;
}

std::weak_ptr<Entity> World::track(EntityId id) const
{
    for (const auto& e : m_entities)
        if (e->id() == id)
            return e;
    return {};
}

std::vector<Entity*> World::entities() const
{
    std::vector<Entity*> result;
    result.reserve(m_entities.size());
    for (const auto& e : m_entities)
        result.push_back(e.get());
    return result;
}

std::vector<Entity*> World::entitiesByDrawOrder() const
{
    auto result = entities();
    std::stable_sort(result.begin(), result.end(),
                     [](const Entity* a, const Entity* b) { return a->layer() < b->layer(); });
    return result;
}

MoveResult World::moveAndCollide(Entity& entity, Vec2 delta)
{
    if (&entity.world() != this)
        throw Error("A entidade nao pertence a este mundo");
    if (!std::isfinite(delta.x) || !std::isfinite(delta.y))
        throw Error("Deslocamento invalido");

    MoveResult result;
    const Vec2 origin = entity.position();

    const Collider& collider = entity.collider();
    if (!collider.enabled || !collider.solid)
    {
        entity.setPosition(origin + delta);
        result.moved = delta;
        return result;
    }

    std::vector<Rect> obstacles;
    for (const auto& other : m_entities)
        if (other.get() != &entity && other->collider().enabled && other->collider().solid)
        {
            const Rect r = other->bounds();
            if (r.width > 0.f && r.height > 0.f)
                obstacles.push_back(r);
        }

    Rect box = entity.bounds();
    // Tiles solidos perto do caminho (area do movimento com uma folga).
    const Rect area{box.x - std::fabs(delta.x) - 1.f, box.y - std::fabs(delta.y) - 1.f,
                    box.width + 2.f * std::fabs(delta.x) + 2.f, box.height + 2.f * std::fabs(delta.y) + 2.f};
    for (const Tilemap& map : m_tilemaps)
        map.solidRectsIn(area, obstacles);
    result.moved.x = sweep(box, delta.x, Axis::X, obstacles, result.blockedX);
    box.x += result.moved.x;
    result.moved.y = sweep(box, delta.y, Axis::Y, obstacles, result.blockedY);

    entity.setPosition(origin + result.moved);
    return result;
}

std::vector<Entity*> World::overlapping(const Entity& entity) const
{
    std::vector<Entity*> result;
    if (!entity.collider().enabled)
        return result;

    // Folga de 1 px: encostar num objeto solido (que bloqueia) tambem conta como contato.
    Rect box = entity.bounds();
    box.x -= 1.f;
    box.y -= 1.f;
    box.width += 2.f;
    box.height += 2.f;
    for (const auto& other : m_entities)
        if (other.get() != &entity && other->collider().enabled && box.intersects(other->bounds()))
            result.push_back(other.get());
    return result;
}

void World::takeFrom(World& other)
{
    if (&other == this)
        return;
    m_entities = std::move(other.m_entities);
    other.m_entities.clear();
    m_tilemaps = std::move(other.m_tilemaps);
    other.m_tilemaps.clear();
    for (const auto& e : m_entities)
        e->m_world = this;
    m_nextId = std::max(m_nextId, other.m_nextId);
}
} // namespace easyrpg
