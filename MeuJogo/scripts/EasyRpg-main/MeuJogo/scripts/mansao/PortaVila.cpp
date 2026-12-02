// PRIVADO (so a cena "mansao"): saida da mansao para a vila. So abre depois de falar com o padre.
// O colisor deve estar habilitado e NAO solido.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaVila : public easyrpg::Script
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
            changeScene("vila_praca", "entrada_mansao");
            return;
        }
        if (espera <= 0.f && !dialogueOpen())
        {
            message("Ainda nao. Fale com o padre antes de sair.");
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(PortaVila)
