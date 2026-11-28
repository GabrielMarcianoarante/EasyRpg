// Porta: colisor habilitado e NAO solido. Leva o jogador para a cena "cemiterio" (ponto "saida_cripta").
#include <EasyRPG.hpp>

class PortaCemiterio : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() == "player")
            changeScene("cemiterio", "saida_cripta");
    }
};

EASYRPG_SCRIPT(PortaCemiterio)
