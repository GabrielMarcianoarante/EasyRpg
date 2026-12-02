// Porta da igreja: so abre depois de falar com o padre (ter a "Bencao" na mochila).
// O colisor deve estar habilitado e NAO solido.
#include <EasyRPG.hpp>

class PortaIgreja : public easyrpg::Script
{
    float espera = 0.f;

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;
        if (inventory().has("Bencao"))
        {
            changeScene("main", "entrada_vila");
            return;
        }
        if (espera <= 0.f && !dialogueOpen())
        {
            message("Ainda nao. Fale com o padre antes de sair.");
            espera = 2.5f;
        }
    }
};

EASYRPG_SCRIPT(PortaIgreja)
