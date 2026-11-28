// O menor jogo possivel com a EasyRPG Engine.
#include <EasyRPG.hpp>

#include <exception>
#include <iostream>

int main()
{
    try
    {
        Game game(800, 600, "Meu RPG");

        auto player = game.createSprite("player.png");
        player.setPosition(100, 100);
        player.setScale(4.f);

        game.onUpdate([&](float dt) {
            Vec2 direction;
            if (game.input().isKeyDown(Key::W)) direction.y -= 1.f;
            if (game.input().isKeyDown(Key::S)) direction.y += 1.f;
            if (game.input().isKeyDown(Key::A)) direction.x -= 1.f;
            if (game.input().isKeyDown(Key::D)) direction.x += 1.f;
            player.move(easyrpg::normalized(direction) * (220.f * dt));
        });

        game.run();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Erro: " << error.what() << '\n';
        return 1;
    }
}
