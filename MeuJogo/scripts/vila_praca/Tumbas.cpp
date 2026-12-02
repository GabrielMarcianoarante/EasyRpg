// PRIVADO (so a cena "vila_praca"): puzzle das 4 lajes azuis (puzzle 3). Fica numa entidade "tumbas" (sem imagem).
// Precisa do bilhete "tumbas" (casa leste do fundo). Ordem: roxa, vermelha, verde, amarela. Errar zera.
// Gemas: entidades gema_0..gema_3 (0 vermelha, 1 amarela, 2 verde, 3 roxa) sobre as lajes dos tiles abaixo.
#include <EasyRPG.hpp>

namespace
{
class Tumbas : public easyrpg::Script
{
    struct Laje { int tx, ty; const char* cor; const char* apagada; const char* acesa; };
    const Laje lajes[4] = {{23, 9, "vermelha", "gema_vermelha.png", "gema_vermelha_acesa.png"},
                           {24, 9, "amarela", "gema_amarela.png", "gema_amarela_acesa.png"},
                           {23, 10, "verde", "gema_verde.png", "gema_verde_acesa.png"},
                           {24, 10, "roxa", "gema_roxa.png", "gema_roxa_acesa.png"}};
    const int ordem[4] = {3, 0, 2, 1};
    int atual = -1, visual[4] = {-1, -1, -1, -1};
    float aviso = 0.f;
    int   visto = -1;

    int posNaOrdem(int i) const { for (int k = 0; k < 4; ++k) if (ordem[k] == i) return k; return 9; }

    void onUpdate(float dt) override
    {
        if (aviso > 0.f) aviso -= dt;
        int& prog = value("tumbas_prog");
        if (visto < 0) visto = value("tumbas_reset");
        if (value("tumbas_reset") != visto) { visto = value("tumbas_reset"); prog = 0; } // o parceiro errou a ordem
        const bool resolvido = value("p_grade") != 0;
        for (int i = 0; i < 4; ++i)
        {
            const int luz = (resolvido || posNaOrdem(i) < prog) ? 1 : 0;
            if (luz == visual[i]) continue;
            visual[i] = luz;
            Sprite g = find("gema_" + std::to_string(i));
            if (g) g.entity().setTexture(luz ? lajes[i].acesa : lajes[i].apagada);
        }
        const Sprite p = find("player");
        if (!p) return;
        const Vec2 q = p.position();
        const int tx = static_cast<int>(std::floor((q.x + 8.f) / 16.f)), ty = static_cast<int>(std::floor((q.y + 16.5f) / 16.f));
        int idx = -1;
        for (int i = 0; i < 4; ++i) if (lajes[i].tx == tx && lajes[i].ty == ty) idx = i;
        if (idx == atual) return;
        atual = idx;
        if (idx < 0 || resolvido) return;
        if (!value("pista_tumbas"))
        {
            if (aviso <= 0.f) { message("A laje esta morna. Nada acontece... ainda.", 3.f); aviso = 4.f; }
            return;
        }
        if (idx == ordem[prog])
        {
            ++prog;
            playSound("blip.wav", 100.f, 1.f + 0.15f * static_cast<float>(prog));
            if (prog >= 4)
            {
                value("p_grade") = 1;
                say("As quatro gemas brilham ao mesmo tempo. Um rangido pesado ecoa ao norte: a grade do portao se abriu!");
            }
            else
                message(std::string("Laje ") + lajes[idx].cor + " acesa (" + std::to_string(prog) + "/4)", 3.f);
        }
        else if (prog > 0 || idx != ordem[0])
        {
            prog = 0; visto = ++value("tumbas_reset");
            value("tumbas_erros") += 1; // a dupla comenta o erro (Momentos)
            playSound("blip.wav", 100.f, 0.5f);
            message("As gemas se apagam. A ordem estava errada. Recomece.", 3.f);
        }
    }
};
} // namespace

EASYRPG_SCRIPT(Tumbas)
