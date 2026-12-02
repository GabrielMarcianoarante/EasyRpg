#include "Input/src/SfmlKeyMap.hpp"

namespace easyrpg::detail
{
std::optional<Key> toKey(sf::Keyboard::Key key)
{
    using S = sf::Keyboard::Key;
    switch (key)
    {
        case S::A: return Key::A;
        case S::B: return Key::B;
        case S::C: return Key::C;
        case S::D: return Key::D;
        case S::E: return Key::E;
        case S::F: return Key::F;
        case S::G: return Key::G;
        case S::H: return Key::H;
        case S::I: return Key::I;
        case S::J: return Key::J;
        case S::K: return Key::K;
        case S::L: return Key::L;
        case S::M: return Key::M;
        case S::N: return Key::N;
        case S::O: return Key::O;
        case S::P: return Key::P;
        case S::Q: return Key::Q;
        case S::R: return Key::R;
        case S::S: return Key::S;
        case S::T: return Key::T;
        case S::U: return Key::U;
        case S::V: return Key::V;
        case S::W: return Key::W;
        case S::X: return Key::X;
        case S::Y: return Key::Y;
        case S::Z: return Key::Z;
        case S::Num0: return Key::Num0;
        case S::Num1: return Key::Num1;
        case S::Num2: return Key::Num2;
        case S::Num3: return Key::Num3;
        case S::Num4: return Key::Num4;
        case S::Num5: return Key::Num5;
        case S::Num6: return Key::Num6;
        case S::Num7: return Key::Num7;
        case S::Num8: return Key::Num8;
        case S::Num9: return Key::Num9;
        case S::Up: return Key::Up;
        case S::Down: return Key::Down;
        case S::Left: return Key::Left;
        case S::Right: return Key::Right;
        case S::Space: return Key::Space;
        case S::Enter: return Key::Enter;
        case S::Escape: return Key::Escape;
        case S::Tab: return Key::Tab;
        case S::Backspace: return Key::Backspace;
        case S::LShift: return Key::LeftShift;
        case S::RShift: return Key::RightShift;
        case S::LControl: return Key::LeftControl;
        case S::RControl: return Key::RightControl;
        case S::LAlt: return Key::LeftAlt;
        case S::RAlt: return Key::RightAlt;
        case S::F1: return Key::F1;
        case S::F2: return Key::F2;
        case S::F3: return Key::F3;
        case S::F4: return Key::F4;
        case S::F5: return Key::F5;
        case S::F6: return Key::F6;
        case S::F7: return Key::F7;
        case S::F8: return Key::F8;
        case S::F9: return Key::F9;
        case S::F10: return Key::F10;
        case S::F11: return Key::F11;
        case S::F12: return Key::F12;
        case S::Period: return Key::Period;
        case S::Comma: return Key::Comma;
        case S::Numpad0: return Key::Num0;
        case S::Numpad1: return Key::Num1;
        case S::Numpad2: return Key::Num2;
        case S::Numpad3: return Key::Num3;
        case S::Numpad4: return Key::Num4;
        case S::Numpad5: return Key::Num5;
        case S::Numpad6: return Key::Num6;
        case S::Numpad7: return Key::Num7;
        case S::Numpad8: return Key::Num8;
        case S::Numpad9: return Key::Num9;
        default: return std::nullopt;
    }
}

std::optional<MouseButton> toMouseButton(sf::Mouse::Button button)
{
    switch (button)
    {
        case sf::Mouse::Button::Left: return MouseButton::Left;
        case sf::Mouse::Button::Right: return MouseButton::Right;
        case sf::Mouse::Button::Middle: return MouseButton::Middle;
        default: return std::nullopt;
    }
}
} // namespace easyrpg::detail
