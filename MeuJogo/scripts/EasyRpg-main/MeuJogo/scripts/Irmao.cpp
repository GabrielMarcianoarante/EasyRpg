// NPC que repete o recado quando o jogador encosta.
#include <EasyRPG.hpp>

class Irmao : public easyrpg::Script
{
    float espera = 0.f;

    void onStart() override { self.setSolid(true); }

    void onUpdate(float dt) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20); // OrdemY: quem esta mais abaixo desenha na frente
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen())
            return;
        espera = 1.5f;
        if (!value("npc_Irmao")) { value("npc_Irmao") = 1; value("stat_npcs") += 1; }
        if (inventory().has("Bencao"))
            say("Irmao", "Que a luz te guie. A porta da frente esta aberta para voce.");
        else
            say("Irmao", "O padre esta te esperando no altar. Siga o tapete vermelho.");
    }
};

EASYRPG_SCRIPT(Irmao)
