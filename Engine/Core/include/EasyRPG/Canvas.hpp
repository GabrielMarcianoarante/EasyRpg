#pragma once

// Tela de desenho para interfaces proprias (menus, paineis, barras, icones).
// Modo imediato: desenhe todo quadro no onUI(); a lista e limpa a cada quadro.
// Coordenadas em pixels da area logica do jogo (0,0 = canto superior esquerdo).
#include "EasyRPG/Math.hpp"
#include "EasyRPG/UiState.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace easyrpg
{
struct CanvasCmd
{
    enum class Type { Rect, Text, Image } type = Type::Rect;
    float       x = 0.f, y = 0.f, w = 0.f, h = 0.f;
    UiColor     fill, outline{0, 0, 0, 0};
    float       thickness = 0.f; ///< contorno do retangulo
    float       scale = 1.f;     ///< texto
    std::string text;            ///< texto ou nome da imagem
};

class Canvas
{
public:
    /// Retangulo preenchido, com contorno opcional.
    void rect(float x, float y, float w, float h, UiColor fill, UiColor outline = {0, 0, 0, 0}, float thickness = 0.f)
    {
        CanvasCmd c;
        c.type = CanvasCmd::Type::Rect;
        c.x = x; c.y = y; c.w = w; c.h = h;
        c.fill = fill; c.outline = outline; c.thickness = thickness;
        m_commands.push_back(std::move(c));
    }
    /// Texto (ASCII e letras acentuadas comuns). scale 0 = tamanho automatico da tela.
    void text(const std::string& text, float x, float y, UiColor color = {}, float scale = 0.f)
    {
        CanvasCmd c;
        c.type = CanvasCmd::Type::Text;
        c.x = x; c.y = y; c.fill = color; c.text = text;
        c.scale = scale > 0.f ? scale : textScale();
        m_commands.push_back(std::move(c));
    }
    /// Imagem de assets/. w e h = 0 usam o tamanho original; 'tint' multiplica a cor.
    void image(const std::string& file, float x, float y, float w = 0.f, float h = 0.f, UiColor tint = {})
    {
        CanvasCmd c;
        c.type = CanvasCmd::Type::Image;
        c.x = x; c.y = y; c.w = w; c.h = h; c.fill = tint; c.text = file;
        m_commands.push_back(std::move(c));
    }

    /// Tamanho da area logica do jogo.
    Vec2  size() const { return m_size; }
    /// Escala de texto automatica (cresce com a tela).
    float textScale() const { return std::max(1.f, std::floor(m_size.y / 320.f)); }
    /// Medidas do texto desenhado (fonte de celula 6x8 por caractere).
    float textWidth(const std::string& s, float scale = 0.f) const
    {
        std::size_t chars = 0;
        for (const char ch : s)
            if ((static_cast<unsigned char>(ch) & 0xC0) != 0x80)
                ++chars;
        return static_cast<float>(chars) * 6.f * (scale > 0.f ? scale : textScale());
    }
    float textHeight(float scale = 0.f) const { return 8.f * (scale > 0.f ? scale : textScale()); }
    /// Mouse em coordenadas do canvas (ja considera redimensionamento da janela).
    Vec2 mouse() const { return m_mouse; }

    // Uso interno da engine.
    const std::vector<CanvasCmd>& commands() const { return m_commands; }
    void                          beginFrame(Vec2 size, Vec2 mouse) { m_commands.clear(); m_size = size; m_mouse = mouse; }

private:
    std::vector<CanvasCmd> m_commands;
    Vec2                   m_size;
    Vec2                   m_mouse;
};
} // namespace easyrpg
