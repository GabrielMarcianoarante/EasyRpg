// PRIVADO (so a cena "vila_praca"): portao do norte. Abre com os DOIS medalhoes (um de cada lado da vila).
// Leva para o cemiterio.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaoNorte : public easyrpg::Script
{
    float espera = 0.f;

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen())
            return;
        if (inventory().has("MedalhaoEsquerdo") && inventory().has("MedalhaoDireito"))
        {
            say("Os dois medalhoes brilham. O portao range e se abre.");
            changeScene("cemiterio");
        }
        else if (espera <= 0.f)
        {
            message("O portao tem dois encaixes: um azul e um vermelho.", 3.f);
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(PortaoNorte)
