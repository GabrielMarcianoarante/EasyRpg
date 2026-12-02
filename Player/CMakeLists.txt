# O jogo = Player/main.cpp + todos os .cpp em <pasta do jogo>/scripts.
# CONFIGURE_DEPENDS: scripts novos entram sozinhos na proxima compilacao.
file(GLOB_RECURSE GAME_SCRIPTS CONFIGURE_DEPENDS "${EASYRPG_GAME_DIR}/scripts/*.cpp")
# Ignora copias do projeto extraidas por engano dentro de scripts/ (ex.: scripts/EasyRpg-main/Editor/...).
list(FILTER GAME_SCRIPTS EXCLUDE REGEX "/scripts/(.*/)?(EasyRpg-main|Editor|Engine|Player|build_jogo)/")
add_executable(MeuJogo main.cpp ${GAME_SCRIPTS})
target_link_libraries(MeuJogo PRIVATE EasyRPG::EasyRPG)
target_compile_definitions(MeuJogo PRIVATE "EASYRPG_PROJECT_DIR=\"${EASYRPG_GAME_DIR}\"")
set_target_properties(MeuJogo PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/editor")
source_group(TREE "${EASYRPG_GAME_DIR}" PREFIX "MeuJogo" FILES ${GAME_SCRIPTS})
easyrpg_configure_target(MeuJogo)
if(MINGW)
    target_link_options(MeuJogo PRIVATE -municode)
endif()
