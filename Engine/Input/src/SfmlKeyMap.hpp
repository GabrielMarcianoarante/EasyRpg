#pragma once

#include "EasyRPG/Input.hpp"

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <optional>

namespace easyrpg::detail
{
std::optional<Key>         toKey(sf::Keyboard::Key key);
std::optional<MouseButton> toMouseButton(sf::Mouse::Button button);
} // namespace easyrpg::detail
