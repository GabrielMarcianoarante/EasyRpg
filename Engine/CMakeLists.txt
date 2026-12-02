add_library(EasyRPG STATIC
    Core/src/Game.cpp
    Core/src/Audio.cpp
    Core/src/Paths.cpp
    Graphics/src/WorldRenderer.cpp
    Graphics/src/Hud.cpp
    Input/src/Input.cpp
    Input/src/SfmlKeyMap.cpp
    World/src/Entity.cpp
    World/src/World.cpp
    World/src/Sprite.cpp
    World/src/Tilemap.cpp
    Resources/src/ResourceManager.cpp
    Scenes/src/Scene.cpp
    Scenes/src/SceneManager.cpp
    Scenes/src/SceneSerializer.cpp
    Scenes/src/MapPackage.cpp
    Scripting/src/ScriptRunner.cpp
    Network/src/NetworkManager.cpp
    Multiplayer/src/Multiplayer.cpp)
add_library(EasyRPG::EasyRPG ALIAS EasyRPG)

# API publica: nenhum destes headers inclui SFML ou nlohmann/json.
foreach(module Core Graphics Input World Resources Scenes Scripting Network Multiplayer)
    target_include_directories(EasyRPG PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/${module}/include")
endforeach()
# Headers internos ("Core/src/Paths.hpp" etc.).
target_include_directories(EasyRPG PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_compile_features(EasyRPG PUBLIC cxx_std_17)
# ENet usa sockets do Windows; PUBLIC para valer tambem no link do .exe do jogo.
if(WIN32)
    target_link_libraries(EasyRPG PUBLIC ws2_32 winmm)
endif()
# ENet: so o modulo Network usa (nenhum header publico inclui enet.h).
target_include_directories(EasyRPG PRIVATE "${enet_SOURCE_DIR}/include")
target_link_libraries(EasyRPG PRIVATE SFML::Graphics nlohmann_json::nlohmann_json enet)
if(EASYRPG_AUDIO)
    target_link_libraries(EasyRPG PRIVATE SFML::Audio)
    target_compile_definitions(EasyRPG PRIVATE EASYRPG_HAS_AUDIO)
endif()
easyrpg_configure_target(EasyRPG)
