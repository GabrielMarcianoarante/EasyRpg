# Logica do editor em biblioteca propria para poder ser testada sem interface.
add_library(EasyRPGEditorCore STATIC EditorDocument.cpp)
target_include_directories(EasyRPGEditorCore
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
    # O editor faz parte da engine e pode usar os headers internos.
    PUBLIC "${PROJECT_SOURCE_DIR}/Engine")
target_link_libraries(EasyRPGEditorCore PUBLIC EasyRPG::EasyRPG SFML::Graphics)
easyrpg_configure_target(EasyRPGEditorCore)

add_executable(EasyRPGEditor main.cpp EditorApp.cpp ScriptPanel.cpp PlayProcess.cpp)
# Sem dependencia do alvo MeuJogo: um erro num script nao pode impedir o editor de abrir.
# O botao Jogar compila o jogo com o mesmo CMake, pasta e configuracao.
target_compile_definitions(EasyRPGEditor PRIVATE
    "EASYRPG_CMAKE=\"${CMAKE_COMMAND}\""
    "EASYRPG_BUILD_DIR=\"${CMAKE_BINARY_DIR}\""
    "EASYRPG_ENGINE_DIR=\"${PROJECT_SOURCE_DIR}\""
    "EASYRPG_GAME_DIR=\"${EASYRPG_GAME_DIR}\""
    "EASYRPG_CONFIG=\"$<CONFIG>\"")
target_link_libraries(EasyRPGEditor PRIVATE EasyRPGEditorCore ImGui-SFML::ImGui-SFML)
set_target_properties(EasyRPGEditor PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/editor")
easyrpg_configure_target(EasyRPGEditor)
if(MINGW)
    target_link_options(EasyRPGEditor PRIVATE -municode)
endif()
