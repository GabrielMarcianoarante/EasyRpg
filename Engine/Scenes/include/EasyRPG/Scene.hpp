#pragma once

#include "EasyRPG/Color.hpp"
#include "EasyRPG/World.hpp"

#include <string>

namespace easyrpg
{
/// Camera padrao da cena, configuravel no editor sem escrever codigo.
struct CameraSettings
{
    float       zoom = 1.f;      ///< 2 = tudo aparece 2x maior.
    std::string follow;          ///< nome da entidade que a camera segue (vazio = nenhuma).
    float       smooth = 0.f;    ///< 0 = gruda no alvo; ate 20 = segue com suavidade.
    bool        clampToMap = false; ///< nao mostra nada fora dos mapas de tiles.
};

class Scene
{
public:
    explicit Scene(std::string name = "main") : m_name(std::move(name)) {}
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    const std::string& name() const { return m_name; }
    void setName(std::string name) { m_name = std::move(name); }

    Color background() const { return m_background; }
    void setBackground(Color color) { m_background = color; }

    CameraSettings&       camera() { return m_camera; }
    const CameraSettings& camera() const { return m_camera; }

    World&       world() { return m_world; }
    const World& world() const { return m_world; }

    /// Substitui fundo e entidades pelos de 'other' (que fica vazia). O nome e preservado.
    void takeContents(Scene& other)
    {
        m_background = other.m_background;
        m_camera = other.m_camera;
        m_world.takeFrom(other.m_world);
    }

private:
    std::string m_name;
    Color       m_background{30, 30, 40, 255};
    CameraSettings m_camera;
    World       m_world;
};
} // namespace easyrpg
