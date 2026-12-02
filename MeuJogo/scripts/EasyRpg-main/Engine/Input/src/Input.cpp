#include "EasyRPG/Input.hpp"

namespace easyrpg
{
namespace
{
template <class States, class Enum>
void apply(States& s, Enum value, bool down)
{
    const auto i = static_cast<std::size_t>(value);
    if (i >= s.down.size() || s.down[i] == down)
        return; // fora do intervalo ou repeticao automatica do teclado
    s.down[i] = down;
    (down ? s.pressed : s.released)[i] = true;
}

template <class Array, class Enum>
bool read(const Array& a, Enum value)
{
    const auto i = static_cast<std::size_t>(value);
    return i < a.size() && a[i];
}
} // namespace

bool Input::isKeyDown(Key key) const { return read(m_keys.down, phys(key)); }
bool Input::wasKeyPressed(Key key) const { return read(m_keys.pressed, phys(key)); }
bool Input::wasKeyReleased(Key key) const { return read(m_keys.released, phys(key)); }
std::optional<Key> Input::firstRawPressed() const
{
    for (std::size_t i = 0; i < m_keys.pressed.size(); ++i)
        if (m_keys.pressed[i])
            return static_cast<Key>(i);
    return std::nullopt;
}
bool Input::isMouseDown(MouseButton b) const { return read(m_buttons.down, b); }
bool Input::wasMousePressed(MouseButton b) const { return read(m_buttons.pressed, b); }
bool Input::wasMouseReleased(MouseButton b) const { return read(m_buttons.released, b); }

void Input::beginFrame()
{
    m_keys.pressed.fill(false);
    m_keys.released.fill(false);
    m_buttons.pressed.fill(false);
    m_buttons.released.fill(false);
}

void Input::setKey(Key key, bool down) { apply(m_keys, key, down); }
void Input::setMouseButton(MouseButton button, bool down) { apply(m_buttons, button, down); }

void Input::setMousePosition(Vec2 screen, Vec2 world)
{
    m_mouseScreen = screen;
    m_mouseWorld = world;
}

void Input::releaseAll()
{
    for (std::size_t i = 0; i < m_keys.down.size(); ++i)
        setKey(static_cast<Key>(i), false);
    for (std::size_t i = 0; i < m_buttons.down.size(); ++i)
        setMouseButton(static_cast<MouseButton>(i), false);
}
} // namespace easyrpg
