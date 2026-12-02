// Porta: colisor habilitado e NAO solido. Leva o jogador para a cena "cripta" (ponto "entrada_cripta").
#include <EasyRPG.hpp>

class PortaCripta : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() == "player")
            changeScene("cripta", "entrada_cripta");
    }
};

EASYRPG_SCRIPT(PortaCripta)
