// PRIVADO (so a cena "vila_praca"): volta para a mansao.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaMansao : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() == "player")
            changeScene("mansao", "entrada_igreja");
    }
};

} // namespace

EASYRPG_SCRIPT(PortaMansao)
