// Inicia o jogo do usuario. Uso opcional: Jogo [pasta_do_projeto] [cena]
// Voce nao precisa mexer aqui: seu codigo fica em MeuJogo/scripts.
#include <EasyRPG.hpp>

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#ifdef _WIN32
#define EASYRPG_MAIN int wmain(int argc, wchar_t** argv)
#else
#define EASYRPG_MAIN int main(int argc, char** argv)
#endif

EASYRPG_MAIN
{
    try
    {
        Game game(960, 640, "O Sino Calado");
        game.fillDesktop(); // janela grande, sem barras pretas
        if (argc > 1)
            game.setProjectRoot(std::filesystem::path(argv[1]).u8string());
        else if (!std::filesystem::is_directory(std::filesystem::u8path(game.projectRoot()) / "scenes"))
            // Rodando pelo Visual Studio / VS Code: usa direto a pasta original do jogo.
            game.setProjectRoot(EASYRPG_PROJECT_DIR);
        const std::string scene = argc > 2 ? std::filesystem::path(argv[2]).u8string() : "titulo"; // tela de inicio; ela leva a "mansao" ao clicar em Novo Jogo

        easyrpg::ScriptRunner scripts(game);
        scripts.changeScene(scene);
        std::cout << "Jogo iniciado na cena '" << scene << "'. Esc fecha." << std::endl;

        game.onUpdate([&](float dt) {
            if (game.input().wasKeyPressed(Key::Escape))
            {
                if (game.inventory().isOpen())
                    game.inventory().close();
                else if (!game.isPaused()) // com menu proprio aberto, o Esc e do menu
                    game.quit();
            }
            if (!game.inventory().isOpen() && !game.isDialogueOpen()) // mochila ou fala = jogo pausado
            {
                if (!game.isPaused())
                    scripts.update(dt);
                scripts.updateUI(dt);
            }
        });
        game.run();
        std::cout << "Jogo encerrado." << std::endl;
    }
    catch (const std::exception& error)
    {
        std::cout << "Erro: " << error.what() << std::endl;
        return 1;
    }
}
