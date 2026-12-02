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
        // Modo dupla: so troca de cena quando os dois chegam na mesma porta, e os dois trocam juntos.
        scripts.setSceneGate([&](const std::string& s, const std::string& e) { return easyrpg::multiplayer().gateScene(game, s, e); });
        // Missoes e puzzles feitos por um jogador contam para o outro (o jogo permite se separar e depois se juntar).
        scripts.shareValuesExcept({"cutscene", "fuga", "classe", "stat_", "tempo_ms", "musica_cena", "m_", "lugar_", "ocu_",
                                   "estranho_", "diario_spread", "fuga_int", "mbdi_visto", "mbd_visto", "mbd_porta_vista", "bd_vista_", "bd_porta_vista", "cap2_fim_eu", "cap3_intro_eu", "cap3_pg", "cap3_diario_eu", "cap3_flash_eu", "vitorias", "tumbas_erros", "mina_erros", "cap3_viuva_gatilho"});
        std::cout << "Jogo iniciado na cena '" << scene << "'. Esc fecha." << std::endl;

        game.onUpdate([&](float dt) {
            easyrpg::multiplayer().update(game, dt); // rede + parceiro (nao faz nada fora do modo dupla)
            scripts.syncValues();                    // missoes/puzzles/portas feitos por um valem para o outro
            if (easyrpg::Multiplayer::SceneGo go; easyrpg::multiplayer().takeSceneGo(go))
            {
                scripts.unstick(); // menu/cutscene esquecido de antes da troca nao pode prender o jogador na cena nova
                scripts.goScene(go.scene, go.entrance);
            }
            if (game.input().wasKeyPressed(Key::F5))
                scripts.unstick(); // botao de emergencia: travou? F5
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
