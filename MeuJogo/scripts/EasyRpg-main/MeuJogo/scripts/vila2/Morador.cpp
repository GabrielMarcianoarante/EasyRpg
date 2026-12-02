// PRIVADO (so a cena "vila2"): moradores. O nome da entidade escolhe as falas (Guarda, Mineira). Encoste para falar.
#include <EasyRPG.hpp>

namespace
{
class Morador : public easyrpg::Script
{
    float espera = 0.f;
    void onStart() override { self.setSolid(true); }
    void onUpdate(float dt) override { self.setLayer(10 + static_cast<int>(self.position().y) + 20); if (espera > 0.f) espera -= dt; }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f) return;
        espera = 1.5f;
        const std::string q = self.entity().name();
        int& v = value("npc2_" + q);
        if (v++ == 0) value("stat_npcs") += 1;
        if (q == "Guarda")
        {
            say(q, "A gruta ao norte esta aberta, mas ninguem desce. Dizem que o fundo canta.");
            say(q, "O mineiro-chefe deixou um verso. Procure nos papeis. Eles guardam mais que lembrancas.");
        }
        else
        {
            say(q, "Meu marido desceu com os outros. A vila disse que ele subiu... mas a cama continua fria.");
            say(q, "Se for a gruta, leia tudo antes. O que esta escrito nao mente.");
        }
    }
};
} // namespace

EASYRPG_SCRIPT(Morador)
