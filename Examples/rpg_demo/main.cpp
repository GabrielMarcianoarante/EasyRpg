// Demo no estilo The Last Relic: WASD/setas, colisao, portas entre cenas e coleta de item.
// As cenas sao JSON e podem ser abertas no EasyRPGEditor.
//
// Convencoes DESTE JOGO (nao da engine), baseadas no nome da entidade:
//   "player"        personagem controlado
//   "portal:<cena>" gatilho que leva para <cena>
//   "spawn:<cena>"  onde o jogador aparece ao chegar vindo de <cena>
//   "relic"         item coletavel
#include <EasyRPG.hpp>

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

namespace
{
constexpr float kSpeed = 80.f; // pixels do mundo por segundo
const std::string kPortal = "portal:";

Vec2 readDirection(const easyrpg::Input& input)
{
    Vec2 d;
    if (input.isKeyDown(Key::W) || input.isKeyDown(Key::Up)) d.y -= 1.f;
    if (input.isKeyDown(Key::S) || input.isKeyDown(Key::Down)) d.y += 1.f;
    if (input.isKeyDown(Key::A) || input.isKeyDown(Key::Left)) d.x -= 1.f;
    if (input.isKeyDown(Key::D) || input.isKeyDown(Key::Right)) d.x += 1.f;
    return easyrpg::normalized(d);
}

Sprite requireSprite(Game& game, const std::string& name)
{
    Sprite sprite = game.findSprite(name);
    if (!sprite)
        throw easyrpg::Error("A cena '" + game.scene().name() + "' precisa de uma entidade '" + name + "'");
    return sprite;
}

// Retorna o nome da cena de destino se o jogador estiver sobre um portal.
std::string touchedPortal(Game& game, const Sprite& player)
{
    for (const easyrpg::Entity* other : game.world().overlapping(player.entity()))
        if (other->name().rfind(kPortal, 0) == 0)
            return other->name().substr(kPortal.size());
    return {};
}
} // namespace

int main(int argc, char** argv)
{
    try
    {
        Game game(960, 640, "EasyRPG - Demo");
        if (argc > 1) // opcional: rpg_demo <pasta do projeto>
            game.setProjectRoot(std::filesystem::path(argv[1]).u8string());

        game.loadScene("scenes/house.json");
        game.loadScene("scenes/village.json"); // a ultima carregada fica ativa
        game.camera().zoom = 3.f;

        bool hasRelic = false;
        std::cout << "WASD ou setas movem. Entre na casa e pegue a reliquia. Esc sai.\n";

        game.onUpdate([&](float dt) {
            if (game.input().wasKeyPressed(Key::Escape))
            {
                game.quit();
                return;
            }

            Sprite player = requireSprite(game, "player");
            player.moveAndCollide(readDirection(game.input()) * (kSpeed * dt));

            const std::string destination = touchedPortal(game, player);
            if (!destination.empty())
            {
                const std::string origin = game.scene().name();
                game.scenes().switchTo(destination);
                player = requireSprite(game, "player");
                player.setPosition(requireSprite(game, "spawn:" + origin).position());
                std::cout << "Cena: " << destination << std::endl;
            }

            if (Sprite relic = game.findSprite("relic"); relic && player.collidesWith(relic))
            {
                relic.destroy();
                hasRelic = true;
                std::cout << "Voce encontrou a reliquia!" << std::endl;
            }

            const easyrpg::Rect box = player.bounds();
            game.camera().center = {box.x + box.width * 0.5f, box.y + box.height * 0.5f};
        });

        game.run();
        std::cout << (hasRelic ? "Fim: reliquia coletada.\n" : "Fim.\n");
    }
    catch (const std::exception& error)
    {
        std::cerr << "Erro: " << error.what() << '\n';
        return 1;
    }
}
