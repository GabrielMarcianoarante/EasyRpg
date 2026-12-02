// Testes que abrem uma janela real. Sem display no Linux, sao marcados como pulados (77).
#include "TestFramework.hpp"

#include <EasyRPG.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>

using namespace easyrpg;
namespace fs = std::filesystem;

class Anda : public Script
{
    int quadros = 0;
    void onUpdate(float) override
    {
        move(10.f, 0.f);
        if (++quadros == 3)
            changeScene("b", "marca");
    }
};
EASYRPG_SCRIPT(Anda)

class Coleta : public Script
{
    void onTouch(Sprite) override
    {
        ++value("itens");
        self.destroy();
    }
};
EASYRPG_SCRIPT(Coleta)

class Quebra : public Script
{
    void onUpdate(float) override { throw Error("proposital"); }
};
EASYRPG_SCRIPT(Quebra)

namespace
{
const fs::path kDemo = fs::u8path(EASYRPG_SOURCE_DIR) / "Examples" / "rpg_demo";
}

TEST(jogo_carrega_recursos_cenas_e_executa_quadros)
{
    Game game(320, 240, "Teste \xc3\xa7");
    game.setProjectRoot(kDemo.u8string());

    Sprite a = game.createSprite("hero.png");
    Sprite b = game.createSprite("hero.png");
    CHECK(game.resources().textureCount() == 1); // reutilizada
    CHECK(a.id() != b.id());
    CHECK(!a.entity().collider().enabled && a.entity().collider().size == (Vec2{16, 20}));
    CHECK(a.entity().name() == "hero");

    const auto before = game.world().size();
    CHECK_THROWS(game.createSprite("nao_existe.png"));
    CHECK(game.world().size() == before);

    Scene& village = game.loadScene("scenes/village.json");
    CHECK(&village == &game.scene() && village.name() == "village");
    Sprite player = game.findSprite("player");
    CHECK(player.isValid());
    Scene& again = game.loadScene("scenes/village.json"); // recarregar
    CHECK(&again == &village);
    CHECK(!player.isValid());
    CHECK(!game.findSprite("ninguem").isValid());

    int frames = 0;
    game.onUpdate([&](float dt) {
        CHECK(dt >= 0.f && dt <= 0.1f);
        if (++frames == 5)
            game.quit();
    });
    game.run();
    CHECK(frames == 5);
    CHECK_THROWS(game.run());
}

TEST(cena_com_imagem_ausente_nao_altera_o_jogo)
{
    Game       game(100, 100, "t");
    const auto file = fs::temp_directory_path() / "easyrpg_quebrada.json";
    std::ofstream(file) << R"({"format":"easyrpg.scene","version":1,"name":"q","entities":[{"id":1,"texture":"zzz.png"}]})";
    CHECK_THROWS(game.loadScene(file.u8string()));
    CHECK(game.scene().name() == "main" && game.scenes().find("q") == nullptr);
    fs::remove(file);
}

TEST(imagem_corrompida_gera_erro)
{
    const auto file = fs::temp_directory_path() / "easyrpg_corrompida.png";
    std::ofstream(file) << "isto nao e um png";
    ResourceManager resources;
    CHECK_THROWS(resources.loadTexture(file.u8string()));
    CHECK(resources.textureCount() == 0);
    fs::remove(file);
}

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

TEST(scripts_cpp_movem_coletam_trocam_de_cena_e_isolam_erros)
{
    const fs::path dir = fs::temp_directory_path() / "easyrpg_scripts";
    fs::remove_all(dir);
    fs::create_directories(dir / "scenes");
    const std::string head = R"({"format":"easyrpg.scene","version":1,"name":)";
    const std::string col = R"("collider":{"enabled":true,"solid":false,"size":[10,10]})";
    std::ofstream(dir / "scenes/main.json") << head + R"("main","entities":[
      {"id":1,"name":"player","script":"Anda",)" + col + R"(},
      {"id":2,"name":"item","position":[15,0],"script":"Coleta",)" + col + R"(},
      {"id":3,"name":"ruim","script":"Quebra"},
      {"id":4,"name":"x","script":"NaoExiste"}]})";
    std::ofstream(dir / "scenes/b.json") << head + R"("b","entities":[
      {"id":1,"name":"player"},{"id":2,"name":"marca","position":[7,8]}]})";

    Game game(100, 100, "s");
    game.setProjectRoot(dir.u8string());
    ScriptRunner runner(game);
    runner.changeScene("main");
    for (int i = 0; i < 3; ++i)
        runner.update(0.016f);
    CHECK(runner.errorCount() == 2); // cada erro reportado uma unica vez
    CHECK(game.scene().name() == "b");
    CHECK(game.findSprite("player").position() == (Vec2{7, 8}));
    runner.changeScene("main"); // estado preservado
    CHECK(!game.findSprite("item").isValid());
    CHECK(game.findSprite("player").position().x == 30.f);
    fs::remove_all(dir);
}
