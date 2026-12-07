// Movimento do personagem: WASD ou setas.
// Zoom e camera sao configurados na cena (editor: clique no fundo da cena, secao "Camera").
#include <EasyRPG.hpp>
#include "Coleta.hpp"

class Jogador : public easyrpg::Script
{
    float velocidade = 80.f; // mude aqui e compile de novo

    float travado = 0.f;

    // Dupla: aplica o que o parceiro pegou/leu (vale em qualquer cena) e destrava cutscene esquecida.
    void sincronizarDupla(float dt)
    {
        Game::NetMsg m;
        while (netTake(m, "coleta:"))
        {
            const std::string resto = m.key.substr(7); // "<cena>:<entidade>"
            value("coletado:" + resto) = 1;
            const auto sep = resto.find(':');
            if (sep != std::string::npos && resto.compare(0, sep, game().scene().name()) == 0)
            {
                Sprite s = find(resto.substr(sep + 1));
                if (s) s.destroy();
            }
        }
        while (netTake(m, "papel:"))
        {
            const int n = std::atoi(m.key.c_str() + 6);
            value("papel_" + std::to_string(n)) = 1;
            Sprite s = find("Papel_" + std::to_string(n));
            if (s) s.destroy();
            message("O parceiro leu o papel " + std::to_string(n), 3.f);
        }
        // seguranca: cutscene/fuga presa (ex.: o parceiro saiu no meio) nao pode prender o jogador para sempre
        if ((value("cutscene") || value("fuga")) && !dialogueOpen()) travado += dt; else travado = 0.f;
        if (travado > 40.f) { value("cutscene") = 0; value("fuga") = 0; travado = 0.f; }
    }

    // Personagem escolhido na tela de inicio (value "personagem": 1 = Aren, 2 = Mira). Para mudar o desenho, troque os PNGs em assets/.
    void onStart() override
    {
        self.entity().setTexture(value("personagem") == 2 ? "personagem_mira.png" : "personagem_aren.png");
    }

    void onUpdate(float dt) override
    {
        if (online()) sincronizarDupla(dt);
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
