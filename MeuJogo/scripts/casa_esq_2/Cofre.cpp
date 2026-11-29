// PRIVADO (so a cena "casa_esq_2"): cofre de 3 digitos (puzzle 2). Senha: 4 1 3. Guarda o MedalhaoEsquerdo.
// A/D escolhe a roda, W/S muda o numero, Enter confirma, Esc sai.
#include <EasyRPG.hpp>

namespace
{
class Cofre : public easyrpg::Script
{
    static constexpr int kSenha[3] = {4, 1, 3};
    bool  perto = false, aberto = false;
    int   dig[3] = {0, 0, 0}, sel = 0;
    float segura = 0.f;
    static const void*& dono() { static const void* d = nullptr; return d; }

    void onStart() override { dono() = nullptr; hideText("dica"); }

    void onUpdate(float) override
    {
        if (aberto) return;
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
        showText("dica", value("p_cofre") ? "[E] Cofre aberto" : "[E] Abrir cofre", 8.f, 30.f);
        if (!keyPressed(Key::E)) return;
        if (value("p_cofre")) { say("O cofre esta aberto e vazio."); return; }
        if (!value("cofre_visto"))
        {
            value("cofre_visto") = 1;
            say("Um cofre pesado com tres rodas numeradas. Preciso descobrir a senha.");
            return;
        }
        aberto = true; sel = 0;
        hideText("dica");
        pauseGame(true);
    }

    void fechar() { aberto = false; pauseGame(false); }

    void onUI(float) override
    {
        if (!aberto) return;
        const Vec2 t = screenSize();
        const float w = 360.f, h = 190.f, x = (t.x - w) / 2.f, y = (t.y - h) / 2.f;
        drawRect(0, 0, t.x, t.y, {0, 0, 0, 150});
        drawRect(x, y, w, h, {15, 15, 30, 245}, {230, 230, 255, 255}, 2.f);
        drawText("COFRE", x + 16, y + 12, {255, 220, 90, 255});
        const float esc = canvas().textScale() * 4.f;
        for (int i = 0; i < 3; ++i)
        {
            const float bx = x + 60 + static_cast<float>(i) * 90, by = y + 40;
            drawRect(bx, by, 70, 70, {30, 30, 50, 255}, i == sel ? easyrpg::UiColor{150, 255, 150, 255} : easyrpg::UiColor{120, 120, 150, 255}, 3.f);
            drawText(std::to_string(dig[i]), bx + 35 - esc * 3, by + 35 - esc * 4, i == sel ? easyrpg::UiColor{150, 255, 150, 255} : easyrpg::UiColor{255, 255, 255, 255}, esc);
        }
        drawText("A/D escolhe  W/S muda  Enter confirma  Esc sai", x + 16, y + h - 26, {170, 170, 190, 255});

        if (keyPressed(Key::A) || keyPressed(Key::Left)) sel = (sel + 2) % 3;
        if (keyPressed(Key::D) || keyPressed(Key::Right)) sel = (sel + 1) % 3;
        if (keyPressed(Key::W) || keyPressed(Key::Up)) dig[sel] = (dig[sel] + 1) % 10;
        if (keyPressed(Key::S) || keyPressed(Key::Down)) dig[sel] = (dig[sel] + 9) % 10;
        if (keyPressed(Key::Escape) || keyPressed(Key::Backspace)) { fechar(); return; }
        if (!keyPressed(Key::Enter)) return;
        fechar();
        if (dig[0] == kSenha[0] && dig[1] == kSenha[1] && dig[2] == kSenha[2])
        {
            value("p_cofre") = 1;
            value("stat_itens") += 1;
            inventory().add("MedalhaoEsquerdo", 1, "medalhao_esquerdo.png");
            playSound("blip.wav", 100.f, 1.3f);
            say("Clique. As rodas travam e a porta do cofre se abre.");
            say("Dentro, um medalhao azul. Voce encontrou: MedalhaoEsquerdo.");
        }
        else
        {
            playSound("blip.wav", 100.f, 0.6f);
            message("A combinacao nao confere.", 3.f);
        }
    }
};
constexpr int Cofre::kSenha[3];
} // namespace

EASYRPG_SCRIPT(Cofre)
