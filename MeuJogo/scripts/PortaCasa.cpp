// Porta: o colisor deve estar habilitado e NAO solido.
#include <EasyRPG.hpp>

class PortaCasa : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() == "player")
            changeScene("house", "entrada_casa");
    }
};

EASYRPG_SCRIPT(PortaCasa)
