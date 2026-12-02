// PRIVADO (so a cena "vila2"): primeiro encontro com o Homem Estranho. Ele so diz "..." e, quando voce se afasta
// para o outro lado da vila e volta, ele nao esta mais la.
#include <EasyRPG.hpp>

namespace
{
class EstranhoVila : public easyrpg::Script
{
    static constexpr float kLonge = 320.f;
    float dist() const { const Sprite p = find("player"); if (!p) return 0.f; const Vec2 a = p.position(), b = self.position(); return std::hypot(a.x - b.x, a.y - b.y); }

    void onStart() override
    {
        const bool foi = value("estranho2_sumiu") != 0;
        self.setSolid(!foi);
        self.entity().setVisible(!foi);
    }
    void onUpdate(float) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20);
        if (value("estranho2_sumiu") && self.entity().visible()) { self.setSolid(false); self.entity().setVisible(false); return; } // o parceiro o fez sumir
        if (value("estranho2_sumiu") || !value("estranho2_falou") || dialogueOpen() || dist() < kLonge) return;
        value("estranho2_sumiu") = 1;
        value("p_estranho") = 1;
        self.setSolid(false);
        self.entity().setVisible(false);
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || value("estranho2_falou")) return;
        value("estranho2_falou") = 1;
        say("Estranho", "...");
    }
};
} // namespace

EASYRPG_SCRIPT(EstranhoVila)
