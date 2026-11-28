// Exemplo de batalha POR TURNOS (estilo Pokemon). Coloque num inimigo com colisor habilitado:
// ao encostar nele a luta comeca. Mostra como combinar: say(), ask(), takeAnswer(), showText/showBar,
// randomInt/chance, after() e inventory().
#include <EasyRPG.hpp>

class Batalha : public easyrpg::Script
{
    std::string nome = "Slime";
    int  hpMaximoInimigo = 20;
    int  hpInimigo = 20;
    int  hpJogador = 30;
    int  hpMaximoJogador = 30;
    bool lutando = false;     // true enquanto a batalha esta rolando
    bool cooldown = false;    // evita recomecar logo apos fugir

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || lutando || cooldown)
            return;
        lutando = true;
        hpInimigo = hpMaximoInimigo;
        say("Um " + nome + " apareceu!");
        atualizarTela();
        ask("O que fazer?", {"Atacar", "Curar", "Fugir"});
    }

    // O jogo fica pausado durante say()/ask(); quando acaba, o onUpdate volta e le a resposta.
    void onUpdate(float) override
    {
        if (!lutando)
            return;
        const int escolha = takeAnswer(); // -1 = ainda nao escolheu
        if (escolha < 0)
            return;

        if (escolha == 0) // Atacar
        {
            const int dano = randomInt(4, 8);
            hpInimigo -= dano;
            say("Voce causou " + std::to_string(dano) + " de dano!");
            if (hpInimigo <= 0)
                return vencer();
        }
        else if (escolha == 1) // Curar
        {
            hpJogador = std::min(hpMaximoJogador, hpJogador + 8);
            say("Voce recuperou vida.");
        }
        else // Fugir
        {
            say("Voce fugiu!");
            return terminar();
        }

        // Turno do inimigo
        if (chance(0.2f))
            say(nome + " errou o ataque!");
        else
        {
            const int dano = randomInt(2, 6);
            hpJogador -= dano;
            say(nome + " causou " + std::to_string(dano) + " de dano!");
        }
        if (hpJogador <= 0)
        {
            say("Voce desmaiou... mas se levantou.");
            hpJogador = hpMaximoJogador;
            return terminar();
        }
        atualizarTela();
        ask("O que fazer?", {"Atacar", "Curar", "Fugir"});
    }

    void vencer()
    {
        say("Voce venceu! Ganhou 1 Gosma.");
        inventory().add("Gosma");
        value("vitorias") += 1;
        playSound("blip.wav");
        clearHud();
        lutando = false;
        self.destroy();
    }

    void terminar()
    {
        clearHud();
        lutando = false;
        cooldown = true;
        after(2.0f, [this] { cooldown = false; }); // espera 2 s antes de poder lutar de novo
    }

    void atualizarTela()
    {
        showText("hpJ", "Voce " + std::to_string(hpJogador) + "/" + std::to_string(hpMaximoJogador), 8, 8);
        showBar("barJ", 8, 28, 100, static_cast<float>(hpJogador) / hpMaximoJogador);
        showText("hpI", nome + " " + std::to_string(hpInimigo) + "/" + std::to_string(hpMaximoInimigo), 8, 44);
        showBar("barI", 8, 64, 100, static_cast<float>(hpInimigo) / hpMaximoInimigo, {220, 70, 70, 255});
    }
};

EASYRPG_SCRIPT(Batalha)
