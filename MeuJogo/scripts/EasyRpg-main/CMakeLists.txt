cmake_minimum_required(VERSION 3.24)
project(EasyRPG VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EASYRPG_BUILD_EDITOR   "Compila o editor visual" ON)
option(EASYRPG_BUILD_EXAMPLES "Compila os exemplos" ON)
option(EASYRPG_BUILD_TESTS    "Compila os testes" ON)
option(EASYRPG_WARNINGS_AS_ERRORS "Trata avisos do codigo da engine como erros" OFF)

# No Visual Studio, F5 roda o jogo.
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT MeuJogo)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Visual Studio acrescenta a configuracao: build/bin/Release ou build/bin/Debug.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

set(EASYRPG_GAME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/MeuJogo" CACHE PATH "Pasta do jogo (scripts, scenes, assets)")

include(cmake/Dependencies.cmake)
include(cmake/EasyRPGHelpers.cmake)

add_subdirectory(Engine)
add_subdirectory(Player)
if(EASYRPG_BUILD_EDITOR)
    add_subdirectory(Editor)
endif()
if(EASYRPG_BUILD_EXAMPLES)
    add_subdirectory(Examples)
endif()
if(EASYRPG_BUILD_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif()
