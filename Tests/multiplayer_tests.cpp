// Teste de ponta a ponta do modo dupla: dois jogos no mesmo processo conversando por UDP real (127.0.0.1).
// Abre janelas; sem display no Linux e pulado (77), como o graphics_tests.
#include "TestFramework.hpp"

#include <EasyRPG.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <thread>

using namespace easyrpg;
namespace fs = std::filesystem;

namespace
{
const fs::path kDemo = fs::u8path(EASYRPG_SOURCE_DIR) / "Examples" / "rpg_demo";

Sprite novoJogador(Game& g, const std::string& cena, float x, float y)
{
    if (!g.scenes().find(cena))
        g.scenes().create(cena);
    g.scenes().switchTo(cena);
    Sprite p = g.createSprite("hero.png");
    p.setName("player");
    p.setPosition(x, y);
    return p;
}

void rodar(Game& a, Multiplayer& ma, Game& b, Multiplayer& mb, int quadros, bool* startA = nullptr, bool* startB = nullptr)
{
    for (int i = 0; i < quadros; ++i)
    {
        ma.update(a, 0.05f);
        mb.update(b, 0.05f);
        if (startA && ma.takeStart()) *startA = true;
        if (startB && mb.takeStart()) *startB = true;
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
}
} // namespace

int main()
{
#if defined(__linux__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY"))
    {
        std::cout << "Sem display: testes graficos pulados\n";
        return 77;
    }
#endif
    return test::runAll();
}

TEST(dupla_conecta_sincroniza_posicao_troca_de_mapa_e_desconecta)
{
    Game hostGame(320, 240, "host"), clientGame(320, 240, "client");
    hostGame.setProjectRoot(kDemo.u8string());
    clientGame.setProjectRoot(kDemo.u8string());

    Sprite hp = novoJogador(hostGame, "mapa", 10.f, 20.f);
    Sprite cp = novoJogador(clientGame, "mapa", 100.f, 50.f);
    hp.setFrames(4, 4); hp.setFrame(5);

    Multiplayer host, client;
    CHECK(host.host(17788));
    CHECK(host.phase() == Multiplayer::Phase::Hosting);
    CHECK(client.join("127.0.0.1", 17788));
    CHECK(client.phase() == Multiplayer::Phase::Connecting);

    bool startHost = false, startClient = false;
    for (int i = 0; i < 100 && !(startHost && startClient); ++i)
        rodar(hostGame, host, clientGame, client, 1, &startHost, &startClient);
    CHECK(startHost && startClient);
    CHECK(host.active() && client.active());

    // Cada um ve o outro na mesma posicao, com o mesmo quadro de animacao.
    rodar(hostGame, host, clientGame, client, 60);
    Entity* naTelaDoHost = hostGame.world().findByName("parceiro_1");
    Entity* naTelaDoClient = clientGame.world().findByName("parceiro_0");
    CHECK(naTelaDoHost != nullptr && naTelaDoClient != nullptr);
    if (naTelaDoHost && naTelaDoClient)
    {
        CHECK_NEAR(naTelaDoHost->position().x, 100.f);
        CHECK_NEAR(naTelaDoHost->position().y, 50.f);
        CHECK_NEAR(naTelaDoClient->position().x, 10.f);
        CHECK(naTelaDoClient->frame() == 5 && naTelaDoClient->frameColumns() == 4);
        CHECK(!naTelaDoHost->collider().enabled); // o parceiro nunca bloqueia nem dispara gatilhos
    }

    // Movimento acompanha.
    cp.setPosition(140.f, 60.f);
    rodar(hostGame, host, clientGame, client, 60);
    if (Entity* e = hostGame.world().findByName("parceiro_1"))
        CHECK_NEAR(e->position().x, 140.f);

    // Parceiro vai para outro mapa: some do meu mapa.
    novoJogador(clientGame, "outro", 0.f, 0.f);
    rodar(hostGame, host, clientGame, client, 40);
    CHECK(hostGame.world().findByName("parceiro_1") == nullptr);

    // Volta: reaparece.
    clientGame.scenes().switchTo("mapa");
    rodar(hostGame, host, clientGame, client, 40);
    CHECK(hostGame.world().findByName("parceiro_1") != nullptr);

    // Client sai: o Host remove o parceiro e continua funcionando.
    client.cancel();
    rodar(hostGame, host, clientGame, client, 60);
    CHECK(hostGame.world().findByName("parceiro_1") == nullptr);
    CHECK(host.active());
    CHECK(clientGame.world().findByName("parceiro_0") == nullptr);
}

TEST(dupla_conexao_sem_host_falha_com_mensagem)
{
    Game game(100, 100, "c");
    Multiplayer client;
    CHECK(client.join("127.0.0.1", 17999));
    for (int i = 0; i < 700 && client.phase() == Multiplayer::Phase::Connecting; ++i)
    {
        client.update(game, 0.01f);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    CHECK(client.phase() == Multiplayer::Phase::Failed);
    CHECK(!client.status().empty());
}
