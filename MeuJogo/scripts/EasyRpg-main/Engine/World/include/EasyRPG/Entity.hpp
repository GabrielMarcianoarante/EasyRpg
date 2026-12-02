#pragma once

#include "EasyRPG/Math.hpp"

#include <cstdint>
#include <string>

namespace easyrpg
{
class World;

using EntityId = std::uint64_t;

/// Colisor retangular. offset e size usam pixels da imagem (sao afetados pela escala).
struct Collider
{
    bool enabled = false;
    bool solid = true; ///< true bloqueia movimento; false serve de gatilho (porta, item).
    Vec2 offset;
    Vec2 size{32.f, 32.f};
};

/// Objeto do mundo. Sempre pertence a um World, que e quem o cria e destroi.
class Entity
{
public:
    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;

    EntityId id() const { return m_id; }

    const std::string& name() const { return m_name; }
    void setName(std::string name) { m_name = std::move(name); }

    /// Caminho da imagem relativo a pasta de assets, com '/'. Vazio = sem imagem.
    const std::string& texture() const { return m_texture; }
    void setTexture(std::string path) { m_texture = std::move(path); }

    /// Nome da classe C++ registrada com EASYRPG_SCRIPT. Vazio = nenhum.
    const std::string& script() const { return m_script; }
    void setScript(std::string path) { m_script = std::move(path); }

    /// Canto superior esquerdo da imagem no mundo.
    Vec2 position() const { return m_position; }
    void setPosition(Vec2 position);

    Vec2 scale() const { return m_scale; }
    void setScale(Vec2 scale);

    /// Rotacao em graus ao redor de position(). E apenas visual: o colisor nao gira.
    float rotation() const { return m_rotation; }
    void  setRotation(float degrees);

    /// Camada de desenho: valores maiores aparecem na frente.
    int  layer() const { return m_layer; }
    void setLayer(int layer) { m_layer = layer; }

    bool visible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

    /// Spritesheet: divide a imagem em colunas x linhas quadros iguais e mostra so o quadro 'frame'
    /// (0 = canto superior esquerdo, depois para a direita e para baixo).
    void setFrames(int columns, int rows)
    {
        m_frameCols = columns < 1 ? 1 : columns;
        m_frameRows = rows < 1 ? 1 : rows;
        m_frame = 0;
    }
    void setFrame(int frame)
    {
        const int last = m_frameCols * m_frameRows - 1;
        m_frame = frame < 0 ? 0 : (frame > last ? last : frame);
    }
    int frameColumns() const { return m_frameCols; }
    int frameRows() const { return m_frameRows; }
    int frame() const { return m_frame; }

    const Collider& collider() const { return m_collider; }
    void setCollider(const Collider& collider);

    /// Colisor em coordenadas do mundo (considera escala, inclusive negativa).
    Rect bounds() const;

    World& world() const { return *m_world; }

private:
    friend class World;
    Entity(World& world, EntityId id, std::string name);

    World*      m_world;
    EntityId    m_id;
    std::string m_name;
    std::string m_texture;
    std::string m_script;
    Vec2        m_position;
    Vec2        m_scale{1.f, 1.f};
    float       m_rotation = 0.f;
    int         m_layer = 0;
    bool        m_visible = true;
    Collider    m_collider;
    int         m_frameCols = 1;
    int         m_frameRows = 1;
    int         m_frame = 0;
};
} // namespace easyrpg
