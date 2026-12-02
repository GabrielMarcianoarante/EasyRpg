// Movimento do personagem: WASD ou setas.
// Zoom e camera sao configurados na cena (editor: clique no fundo da cena, secao "Camera").
#include <EasyRPG.hpp>

class Jogador : public easyrpg::Script
{
    float velocidade = 80.f; // mude aqui e compile de novo

    void onUpdate(float dt) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20); // OrdemY: quem esta mais abaixo desenha na frente
        if (value("cutscene")) return; // cena roteirizada (ex.: fuga do ocultista): outro script move o jogador
        Vec2 direcao;
        if (keyDown(Key::W) || keyDown(Key::Up)) direcao.y -= 1.f;
        if (keyDown(Key::S) || keyDown(Key::Down)) direcao.y += 1.f;
        if (keyDown(Key::A) || keyDown(Key::Left)) direcao.x -= 1.f;
        if (keyDown(Key::D) || keyDown(Key::Right)) direcao.x += 1.f;

        const Vec2 passo = easyrpg::normalized(direcao) * ((value("fuga") ? velocidade * 1.25f : velocidade) * dt);
        move(passo.x, passo.y);
        combinar();
    }

    // Juntar itens da mochila (tecla C). Para novas receitas, acrescente uma linha na tabela.
    struct Receita { const char* a; const char* b; const char* resultado; const char* icone; };
    static const std::vector<Receita>& receitas()
    {
        static const std::vector<Receita> r = {{"Vela", "Fosforos", "VelaAcesa", "vela.png"}};
        return r;
    }

    void combinar()
    {
        const Receita* achada = nullptr;
        for (const Receita& r : receitas())
            if (inventory().has(r.a) && inventory().has(r.b)) { achada = &r; break; }
        if (!achada) { hideText("combinar"); return; }
        showText("combinar", std::string("[C] Juntar: ") + achada->a + " + " + achada->b, 8.f, 52.f);
        if (!keyPressed(Key::C)) return;
        inventory().remove(achada->a);
        inventory().remove(achada->b);
        inventory().add(achada->resultado, 1, achada->icone);
        value("p_combinou") = 1;
        playSound("blip.wav", 100.f, 1.3f);
        message(std::string("Voce juntou: ") + achada->a + " + " + achada->b + " = " + achada->resultado, 4.f);
    }
};

EASYRPG_SCRIPT(Jogador)
