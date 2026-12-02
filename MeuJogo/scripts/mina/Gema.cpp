// PRIVADO (so a cena "mina"): puzzle das 4 gemas. Entidades gema_0..gema_3 (0 vermelha, 1 amarela, 2 verde, 3 roxa).
// A ordem esta no verso do Papel 15 (achado na propria mina): amarela, vermelha, verde, roxa. Encostar fora de ordem zera.
#include <EasyRPG.hpp>

namespace
{
class Gema : public easyrpg::Script
{
    const char* cor[4] = {"vermelha", "amarela", "verde", "roxa"};
    const int ordem[4] = {1, 0, 2, 3};
    float espera = 0.f;

    int indice() const { const std::string n = self.entity().name(); return std::atoi(n.c_str() + n.find_last_of('_') + 1); }
    void pintar(int i, bool acesa) { Sprite g = find("gema_" + std::to_string(i)); if (g) g.entity().setTexture(std::string("gema_") + cor[i] + (acesa ? "_acesa.png" : ".png")); }
    bool acesa(int i) const { for (int k = 0; k < 4; ++k) if (ordem[k] == i) return k < const_cast<Gema*>(this)->value("mina_prog"); return false; }

    int visto = 0, pintada = -1;
    void atualizar() { const int a = (value("p_mina") != 0 || acesa(indice())) ? 1 : 0; if (a != pintada) { pintada = a; pintar(indice(), a != 0); } }
    void onStart() override { visto = value("mina_reset"); atualizar(); }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (value("mina_reset") != visto) { visto = value("mina_reset"); value("mina_prog") = 0; } // o parceiro errou a ordem
        atualizar(); // reflete as gemas acesas pelo parceiro
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen() || value("p_mina")) return;
        espera = 0.8f;
        int& prog = value("mina_prog");
        if (!value("papel_15")) { message("A gema esta fria. Talvez haja um verso por aqui.", 3.f); return; }
        const int i = indice();
        if (i == ordem[prog])
        {
            ++prog; pintar(i, true); playSound("blip.wav", 100.f, 1.f + 0.15f * static_cast<float>(prog));
            if (prog >= 4)
            {
                value("p_mina") = 1;
                inventory().add("ReliquiaFragmento", 1, "relic.png");
                value("stat_itens") += 1;
                say("As quatro gemas brilham juntas. Uma laje se abre na rocha e revela um fragmento de reliquia.");
                say("Voce encontrou: Fragmento de Reliquia.");
            }
        }
        else
        {
            prog = 0; visto = ++value("mina_reset"); pintada = 0; value("mina_erros") += 1; playSound("blip.wav", 100.f, 0.5f); // a dupla comenta o erro (Momentos)
            for (int k = 0; k < 4; ++k) pintar(k, false);
            message("As gemas se apagam. A ordem estava errada.", 3.f);
        }
    }
};
} // namespace

EASYRPG_SCRIPT(Gema)
