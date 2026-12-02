#pragma once

#include "EasyRPG/Entity.hpp"
#include "EasyRPG/Tilemap.hpp"

#include <memory>
#include <string>
#include <vector>

namespace easyrpg
{
struct MoveResult
{
    Vec2 moved;            ///< Deslocamento realmente aplicado.
    bool blockedX = false; ///< Um colisor solido limitou o eixo X.
    bool blockedY = false;
};

/// Dono das entidades de uma cena e responsavel pelas colisoes.
class World
{
public:
    World() = default;
    World(const World&) = delete;
    World& operator=(const World&) = delete;

    /// A referencia vale ate a entidade ser destruida.
    Entity& createEntity(const std::string& name = "Entidade");

    /// Usado ao carregar cenas. Lanca Error se o id for 0, grande demais ou repetido.
    Entity& createEntityWithId(EntityId id, const std::string& name);

    /// Copia todas as propriedades. Retorna nullptr se o id nao existir.
    Entity* duplicate(EntityId id);

    bool destroy(EntityId id);
    void clear();

    Entity*       find(EntityId id);
    const Entity* find(EntityId id) const;
    /// Primeira entidade com esse nome, ou nullptr.
    Entity* findByName(const std::string& name);

    /// Referencia fraca: expira quando a entidade e destruida.
    std::weak_ptr<Entity> track(EntityId id) const;

    std::size_t size() const { return m_entities.size(); }

    /// Mapas de tiles da cena (desenhados e usados nas colisoes junto com as entidades).
    std::vector<Tilemap>&       tilemaps() { return m_tilemaps; }
    const std::vector<Tilemap>& tilemaps() const { return m_tilemaps; }
    /// Primeiro mapa com esse nome, ou nullptr.
    Tilemap* findTilemap(const std::string& name);

    /// Entidades na ordem de criacao. Os ponteiros deixam de valer quando a entidade e
    /// destruida: se for destruir durante um laco, guarde os ids e destrua depois.
    std::vector<Entity*> entities() const;
    /// Entidades ordenadas por camada; empates mantem a ordem de criacao.
    std::vector<Entity*> entitiesByDrawOrder() const;

    /// Move parando nos colisores solidos. Resolve X e depois Y (permite deslizar na parede)
    /// e nao atravessa obstaculos mesmo com deslocamentos grandes.
    /// Sem colisor habilitado e solido, a entidade se move livremente.
    MoveResult moveAndCollide(Entity& entity, Vec2 delta);

    /// Entidades com colisor habilitado que se sobrepoem ao colisor desta.
    std::vector<Entity*> overlapping(const Entity& entity) const;

    /// Substitui o conteudo deste mundo pelo de outro, que fica vazio.
    void takeFrom(World& other);

private:
    std::vector<std::shared_ptr<Entity>> m_entities;
    std::vector<Tilemap>                 m_tilemaps;
    EntityId                             m_nextId = 1;
};
} // namespace easyrpg
