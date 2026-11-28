#pragma once

#include "EasyRPG/World.hpp"

namespace easyrpg
{
/// Referencia leve e copiavel para uma entidade.
/// Se a entidade for destruida (ou a cena recarregada), isValid() retorna false
/// e qualquer outro metodo lanca Error em vez de acessar memoria invalida.
class Sprite
{
public:
    Sprite() = default;
    explicit Sprite(std::weak_ptr<Entity> entity) : m_entity(std::move(entity)) {}

    bool isValid() const { return !m_entity.expired(); }
    explicit operator bool() const { return isValid(); }

    /// Acesso completo a entidade.
    Entity& entity() const;
    EntityId id() const { return entity().id(); }

    Vec2 position() const { return entity().position(); }
    void setPosition(float x, float y) { entity().setPosition({x, y}); }
    void setPosition(Vec2 position) { entity().setPosition(position); }

    /// Move ignorando colisoes.
    void move(Vec2 delta) { setPosition(position() + delta); }
    /// Move respeitando colisores solidos.
    MoveResult moveAndCollide(Vec2 delta);

    void setScale(float uniform) { entity().setScale({uniform, uniform}); }
    void setScale(float x, float y) { entity().setScale({x, y}); }
    void setRotation(float degrees) { entity().setRotation(degrees); }
    void setLayer(int layer) { entity().setLayer(layer); }
    void setName(const std::string& name) { entity().setName(name); }
    void setVisible(bool visible) { entity().setVisible(visible); }
    /// Spritesheet: setFrames(4, 4) divide a imagem em 4x4 quadros; setFrame(n) escolhe o quadro.
    void setFrames(int columns, int rows) { entity().setFrames(columns, rows); }
    void setFrame(int frame) { entity().setFrame(frame); }

    /// Liga o colisor mantendo tamanho e deslocamento atuais.
    void enableCollider(bool solid = true);
    /// true = bloqueia quem passa; false = atravessa (continua avisando onTouch). Liga o colisor se estava desligado.
    void setSolid(bool solid) { enableCollider(solid); }
    /// Define e liga um colisor (pixels da imagem).
    void setCollider(Vec2 offset, Vec2 size, bool solid = true);

    Rect bounds() const { return entity().bounds(); }
    /// true se os dois colisores habilitados se sobrepoem.
    bool collidesWith(const Sprite& other) const;

    void destroy();

private:
    std::weak_ptr<Entity> m_entity;
};
} // namespace easyrpg
