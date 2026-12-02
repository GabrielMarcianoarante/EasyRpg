#pragma once

// Header unico para jogos. Nenhum tipo da SFML e exposto.
#include "EasyRPG/Camera.hpp"
#include "EasyRPG/Canvas.hpp"
#include "EasyRPG/Menu.hpp"
#include "EasyRPG/Color.hpp"
#include "EasyRPG/Error.hpp"
#include "EasyRPG/Game.hpp"
#include "EasyRPG/Input.hpp"
#include "EasyRPG/Inventory.hpp"
#include "EasyRPG/Math.hpp"
#include "EasyRPG/Multiplayer.hpp"
#include "EasyRPG/ResourceManager.hpp"
#include "EasyRPG/SceneSerializer.hpp"
#include "EasyRPG/Tilemap.hpp"
#include "EasyRPG/ScriptRunner.hpp"
#include "EasyRPG/Sprite.hpp"

// Atalhos para os tipos mais usados. O restante fica em easyrpg::.
using easyrpg::Game;
using easyrpg::Key;
using easyrpg::MouseButton;
using easyrpg::Sprite;
using easyrpg::Vec2;
