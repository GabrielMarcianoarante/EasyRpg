// Movimento do personagem: WASD ou setas.
// Zoom e camera sao configurados na cena (editor: clique no fundo da cena, secao "Camera").
#include <EasyRPG.hpp>

class Jogador : public easyrpg::Script
{
    float velocidade = 80.f; // mude aqui e compile de novo

    void onUpdate(float dt) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20); // OrdemY: quem esta mais abaixo desenha na frente
        Vec2 direcao;
        if (keyDown(Key::W) || keyDown(Key::Up)) direcao.y -= 1.f;
        if (keyDown(Key::S) || keyDown(Key::Down)) direcao.y += 1.f;
        if (keyDown(Key::A) || keyDown(Key::Left)) direcao.x -= 1.f;
        if (keyDown(Key::D) || keyDown(Key::Right)) direcao.x += 1.f;

        const Vec2 passo = easyrpg::normalized(direcao) * (velocidade * dt);
        move(passo.x, passo.y);

    }
};

EASYRPG_SCRIPT(Jogador)
