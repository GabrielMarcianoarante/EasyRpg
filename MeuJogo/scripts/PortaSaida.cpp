// Porta: o colisor deve estar habilitado e NAO solido.
#include <EasyRPG.hpp>

class PortaSaida : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() == "player")
            changeScene("main", "entrada_vila");
    }
};

EASYRPG_SCRIPT(PortaSaida)
