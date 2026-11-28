// Fala quando o jogador encosta. VOCE escolhe se o objeto bloqueia ou se da para atravessar:
//   solido = true   -> bloqueia (mesa, parede) e fala ao encostar
//   solido = false  -> atravessa e fala ao encostar
// (O colisor precisa existir; este script liga ele sozinho.)
#include <EasyRPG.hpp>

class Falar : public easyrpg::Script
{
    bool  solido = true;   // <- mude aqui: true bloqueia, false atravessa
    float espera = 0.f;    // evita repetir a fala enquanto o jogador continua encostado

    void onStart() override { self.setSolid(solido); }

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen())
            return;
        say("Nao tem nada nessa mesa.");
        // say("Narrador", "Outra fala, com nome de quem fala.");
        espera = 1.5f;
    }
};

EASYRPG_SCRIPT(Falar)
