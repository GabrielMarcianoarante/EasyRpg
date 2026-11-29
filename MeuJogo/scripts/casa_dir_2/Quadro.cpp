// PRIVADO (so a cena "casa_dir_2"): quadro com compartimento secreto. Abre quando os 3 relogios estao em 3:07.
#include <EasyRPG.hpp>

namespace
{
class Quadro : public easyrpg::Script
{
    bool perto = false;
    static const void*& dono() { static const void* d = nullptr; return d; }

    void onStart() override { dono() = nullptr; hideText("dica"); }

    void onUpdate(float) override
    {
        const Sprite p = find("player");
        bool agora = false;
        if (p && !dialogueOpen() && !gamePaused())
        {
            const Vec2 a = self.position(), q = p.position();
            const float dx = (a.x + 8.f) - (q.x + 8.f), dy = (a.y + 8.f) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 26.f * 26.f;
        }
        if (agora && !perto && !dono()) { dono() = this; perto = true; }
        if (!agora && perto) { perto = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto) return;
        showText("dica", "[E] Examinar o quadro", 8.f, 30.f);
        if (!keyPressed(Key::E)) return;
        if (value("p_quadro"))
            say("A moldura esta aberta como uma portinhola. O compartimento esta vazio.");
        else if (value("p_relogios"))
        {
            value("p_quadro") = 1;
            value("stat_itens") += 1;
            inventory().add("ChaveFerrugem", 1, "chave_ferrugem.png");
            playSound("blip.wav");
            say("Os relogios voltaram a andar. A trava do quadro se solta com um estalo!");
            say("Atras da moldura ha um compartimento. Voce encontrou: ChaveFerrugem.");
        }
        else
        {
            say("Um retrato de olhos vermelhos. A moldura esta presa por uma trava, e ouco um tique-taque la dentro.");
            say("Parece ligada aos relogios da vila.");
        }
    }
};
} // namespace

EASYRPG_SCRIPT(Quadro)
