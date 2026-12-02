#pragma once

#include "EasyRPG/Math.hpp"

#include <array>
#include <cstddef>
#include <optional>

namespace easyrpg
{
enum class Key
{
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    Up, Down, Left, Right,
    Space, Enter, Escape, Tab, Backspace,
    LeftShift, RightShift, LeftControl, RightControl, LeftAlt, RightAlt,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    Period, Comma, ///< ponto e virgula (digitar IP)
    Count
};

enum class MouseButton { Left, Right, Middle, Count };

/// Estado do teclado e mouse em um quadro. O Game o atualiza a partir dos eventos da janela.
class Input
{
public:
    /// Mantida pressionada.
    bool isKeyDown(Key key) const;
    /// Verdadeiro apenas no quadro em que foi pressionada.
    bool wasKeyPressed(Key key) const;
    /// Verdadeiro apenas no quadro em que foi solta.
    bool wasKeyReleased(Key key) const;

    /// Remapeamento: o jogo consulta a tecla "logica" (ex.: E) e o jogador escolhe a tecla fisica.
    void setBinding(Key logical, Key physical) { m_remap[static_cast<std::size_t>(logical)] = static_cast<int>(physical); }
    void clearBindings() { m_remap.fill(-1); }
    /// Primeira tecla fisica apertada neste quadro (sem remapeamento); usada na tela de controles.
    std::optional<Key> firstRawPressed() const;

    bool isMouseDown(MouseButton button) const;
    bool wasMousePressed(MouseButton button) const;
    bool wasMouseReleased(MouseButton button) const;

    /// Pixels da janela.
    Vec2 mousePosition() const { return m_mouseScreen; }
    /// Coordenadas do mundo, considerando camera e redimensionamento.
    Vec2 mouseWorldPosition() const { return m_mouseWorld; }

    // Alimentacao de estado (usada pela engine e por testes).
    void beginFrame();
    void setKey(Key key, bool down);
    void setMouseButton(MouseButton button, bool down);
    void setMousePosition(Vec2 screen, Vec2 world);
    /// Solta tudo; evita teclas "presas" quando a janela perde o foco.
    void releaseAll();

private:
    template <std::size_t N>
    struct States
    {
        std::array<bool, N> down{};
        std::array<bool, N> pressed{};
        std::array<bool, N> released{};
    };

    States<static_cast<std::size_t>(Key::Count)>         m_keys;
    States<static_cast<std::size_t>(MouseButton::Count)> m_buttons;
    std::array<int, static_cast<std::size_t>(Key::Count)> m_remap = [] { std::array<int, static_cast<std::size_t>(Key::Count)> a{}; a.fill(-1); return a; }();
    std::size_t phys(Key k) const { const int r = m_remap[static_cast<std::size_t>(k)]; return r < 0 ? static_cast<std::size_t>(k) : static_cast<std::size_t>(r); }
    Vec2 m_mouseScreen;
    Vec2 m_mouseWorld;
};
} // namespace easyrpg
