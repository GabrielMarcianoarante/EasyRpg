# Versoes fixadas e compativeis entre si.
# ATENCAO: ImGui-SFML 3.0 exige Dear ImGui >= 1.91.1 e < 1.92. Nao atualize o ImGui isoladamente.
include(FetchContent)

# Tudo estatico: nenhum DLL de terceiros precisa ser copiado para o lado do .exe.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# --- SFML ---
option(EASYRPG_AUDIO "Som e musica (SFML Audio)" ON)
set(SFML_BUILD_AUDIO ${EASYRPG_AUDIO} CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW TRUE
    EXCLUDE_FROM_ALL
    SYSTEM)

# --- nlohmann/json ---
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
    EXCLUDE_FROM_ALL
    SYSTEM)

# --- ENet (rede UDP do multiplayer em LAN/VPN) ---
FetchContent_Declare(enet
    GIT_REPOSITORY https://github.com/lsalzman/enet.git
    GIT_TAG v1.3.18
    GIT_SHALLOW TRUE
    EXCLUDE_FROM_ALL
    SYSTEM)

FetchContent_MakeAvailable(SFML nlohmann_json enet)

# --- Dear ImGui + ImGui-SFML (somente o editor usa) ---
if(EASYRPG_BUILD_EDITOR)
    # O ImGui nao tem CMakeLists.txt: MakeAvailable apenas baixa os fontes.
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.9b
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(imgui)

    set(IMGUI_DIR "${imgui_SOURCE_DIR}" CACHE PATH "" FORCE)
    set(IMGUI_SFML_FIND_SFML OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(imgui_sfml
        GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
        GIT_TAG v3.0
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL
        SYSTEM)
    FetchContent_MakeAvailable(imgui_sfml)
    # imgui_stdlib permite editar std::string diretamente nos campos de texto.
    target_sources(ImGui-SFML PRIVATE "${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp")
    target_include_directories(ImGui-SFML PUBLIC "$<BUILD_INTERFACE:${imgui_SOURCE_DIR}/misc/cpp>")
endif()
