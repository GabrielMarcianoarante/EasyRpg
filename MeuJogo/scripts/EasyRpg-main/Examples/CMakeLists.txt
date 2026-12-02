# Cada exemplo ganha sua pasta de saida, com os dados copiados ao lado do executavel.
function(easyrpg_add_example name folder)
    add_executable(${name} ${folder}/main.cpp)
    target_link_libraries(${name} PRIVATE EasyRPG::EasyRPG)
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${name}")
    easyrpg_configure_target(${name})

    # Alvo separado (e nao POST_BUILD) para que editar assets/cenas atualize a copia
    # mesmo quando o executavel nao precisa ser religado.
    set(commands "")
    foreach(data assets scenes)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${folder}/${data}")
            list(APPEND commands COMMAND ${CMAKE_COMMAND} -E copy_directory
                 "${CMAKE_CURRENT_SOURCE_DIR}/${folder}/${data}" "$<TARGET_FILE_DIR:${name}>/${data}")
        endif()
    endforeach()
    add_custom_target(${name}_data ALL ${commands} VERBATIM)
    add_dependencies(${name}_data ${name})
endfunction()

easyrpg_add_example(hello hello)
easyrpg_add_example(rpg_demo rpg_demo)
