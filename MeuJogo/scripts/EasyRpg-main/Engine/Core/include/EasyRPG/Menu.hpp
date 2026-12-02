#pragma once

// Menu pronto, feito so com o Canvas e o Input (serve de exemplo para criar o seu).
//   Menu m; m.title("Pausa").items({"Continuar", "Salvar", "Sair"});
//   no onUI():  int r = m.run(game());   // -1 = nada; 0,1,2... = escolhido; kCancel = Esc/X
#include "EasyRPG/Game.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace easyrpg
{
class Menu
{
public:
    static constexpr int kCancel = -2;

    Menu& title(std::string t) { m_title = std::move(t); return *this; }
    Menu& items(std::vector<std::string> list)
    {
        m_items = std::move(list);
        m_cursor = std::clamp(m_cursor, 0, std::max(0, static_cast<int>(m_items.size()) - 1));
        return *this;
    }
    /// Posicao do canto superior esquerdo. Sem chamar, o menu fica centralizado.
    Menu& at(float x, float y) { m_x = x; m_y = y; m_centered = false; return *this; }
    /// Largura minima em pixels (0 = ajusta ao texto).
    Menu& minWidth(float w) { m_minWidth = w; return *this; }
    /// Habilita/desabilita uma opcao (desabilitada aparece cinza e nao pode ser escolhida).
    Menu& enable(int index, bool on)
    {
        if (index < 0) return *this;
        if (m_enabled.size() < m_items.size()) m_enabled.resize(m_items.size(), true);
        if (static_cast<std::size_t>(index) < m_enabled.size()) m_enabled[static_cast<std::size_t>(index)] = on;
        return *this;
    }

    bool open() const { return m_open; }
    void show() { m_open = true; m_cursor = 0; }
    void hide() { m_open = false; }
    int  cursor() const { return m_cursor; }

    /// Atualiza (teclado e mouse) e desenha. Chame todo quadro no onUI().
    int run(Game& game)
    {
        const int result = update(game.input(), game.canvas());
        draw(game.canvas());
        return result;
    }

    int update(const Input& in, const Canvas& c)
    {
        if (!m_open || m_items.empty())
            return -1;
        const Layout l = layout(c);
        const int    n = static_cast<int>(m_items.size());
        if (in.wasKeyPressed(Key::Up) || in.wasKeyPressed(Key::W)) m_cursor = step(-1, n);
        if (in.wasKeyPressed(Key::Down) || in.wasKeyPressed(Key::S)) m_cursor = step(1, n);

        bool clicked = false;
        const Vec2 mouse = c.mouse();
        if (mouse.x >= l.x && mouse.x <= l.x + l.w)
            for (int i = 0; i < n; ++i)
            {
                const float top = l.rowsY + static_cast<float>(i) * l.rowH;
                if (mouse.y >= top && mouse.y < top + l.rowH && mouseMoved(mouse))
                    m_cursor = i;
                if (mouse.y >= top && mouse.y < top + l.rowH && in.wasMousePressed(MouseButton::Left))
                {
                    m_cursor = i;
                    clicked = true;
                }
            }
        m_lastMouse = mouse;

        if (in.wasKeyPressed(Key::Escape) || in.wasKeyPressed(Key::Backspace))
            return kCancel;
        if (clicked || in.wasKeyPressed(Key::Enter) || in.wasKeyPressed(Key::Space) || in.wasKeyPressed(Key::Z))
            return isEnabled(m_cursor) ? m_cursor : -1;
        return -1;
    }

    void draw(Canvas& c) const
    {
        if (!m_open || m_items.empty())
            return;
        const Layout l = layout(c);
        const float  s = c.textScale();
        c.rect(l.x, l.y, l.w, l.h, {15, 15, 30, 225}, {230, 230, 255, 255}, 2.f);
        if (!m_title.empty())
            c.text(m_title, l.x + l.pad, l.y + l.pad, {255, 220, 90, 255}, s);
        for (std::size_t i = 0; i < m_items.size(); ++i)
        {
            const bool  on = static_cast<int>(i) == m_cursor;
            const float y = l.rowsY + static_cast<float>(i) * l.rowH;
            UiColor     color = on ? UiColor{150, 255, 150, 255} : UiColor{255, 255, 255, 255};
            if (!isEnabled(static_cast<int>(i)))
                color = {120, 120, 130, 255};
            c.text((on ? "> " : "  ") + m_items[i], l.x + l.pad, y + (l.rowH - c.textHeight(s)) * 0.5f, color, s);
        }
    }

private:
    struct Layout { float x, y, w, h, pad, rowH, rowsY; };

    Layout layout(const Canvas& c) const
    {
        const float s = c.textScale();
        const float pad = 8.f * s, rowH = 12.f * s;
        float       w = std::max(m_minWidth, c.textWidth(m_title, s));
        for (const auto& it : m_items)
            w = std::max(w, c.textWidth("> " + it, s));
        w += pad * 2.f;
        const float titleH = m_title.empty() ? 0.f : rowH;
        const float h = pad * 2.f + titleH + rowH * static_cast<float>(m_items.size());
        const float x = m_centered ? (c.size().x - w) * 0.5f : m_x;
        const float y = m_centered ? (c.size().y - h) * 0.5f : m_y;
        return {x, y, w, h, pad, rowH, y + pad + titleH};
    }
    bool isEnabled(int i) const
    {
        return static_cast<std::size_t>(i) >= m_enabled.size() || m_enabled[static_cast<std::size_t>(i)];
    }
    int step(int dir, int n) const
    {
        int i = m_cursor;
        for (int k = 0; k < n; ++k)
        {
            i = (i + dir + n) % n;
            if (isEnabled(i))
                return i;
        }
        return m_cursor;
    }
    bool mouseMoved(Vec2 m) const { return m.x != m_lastMouse.x || m.y != m_lastMouse.y; }

    std::string              m_title;
    std::vector<std::string> m_items;
    std::vector<bool>        m_enabled;
    float                    m_x = 0.f, m_y = 0.f, m_minWidth = 0.f;
    bool                     m_centered = true;
    bool                     m_open = false;
    int                      m_cursor = 0;
    Vec2                     m_lastMouse;
};
} // namespace easyrpg
