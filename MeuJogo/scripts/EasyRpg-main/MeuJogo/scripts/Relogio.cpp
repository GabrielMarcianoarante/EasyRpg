// Relogio parado (puzzle 1). Nomes: relogio_oeste, relogio_praca, relogio_leste. Chegue perto e aperte E.
// A/D escolhe hora ou minuto, W/S muda, Enter confirma, Esc cancela. Todos em 3:07 soltam o quadro da casa leste.
#include <EasyRPG.hpp>

class Relogio : public easyrpg::Script
{
    bool  perto = false, aberto = false;
    int   hora = 12, minuto = 0, sel = 0;
    float segura = 0.f;
    std::string id;
    static const void*& dono() { static const void* d = nullptr; return d; }

    void onStart() override
    {
        dono() = nullptr; hideText("dica");
        const std::string n = self.entity().name();
        id = n.substr(n.find('_') + 1);
        if (id == "oeste") { hora = 9; minuto = 40; }
        else if (id == "praca") { hora = 5; minuto = 15; }
        else { hora = 11; minuto = 50; }
    }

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
        showText("dica", value("rel_" + id) ? "[E] Relogio" : "[E] Ajustar relogio", 8.f, 30.f);
        if (!keyPressed(Key::E)) return;
        if (value("rel_" + id))
        {
            say("O relogio marca 3:07 e o pendulo balanca de novo. Tic. Tac.");
            return;
        }
        aberto = true; sel = 0; segura = 0.f;
        hideText("dica");
        pauseGame(true);
    }

    int passo(bool cima, bool baixo, float dt)
    {
        if (keyPressed(Key::W) || keyPressed(Key::Up)) { segura = 0.f; return 1; }
        if (keyPressed(Key::S) || keyPressed(Key::Down)) { segura = 0.f; return -1; }
        if (cima || baixo)
        {
            const float antes = segura;
            segura += dt;
            if (segura > 0.4f && static_cast<int>((segura - 0.4f) / 0.07f) != static_cast<int>((antes - 0.4f) / 0.07f))
                return cima ? 1 : -1;
        }
        else segura = 0.f;
        return 0;
    }

    void fechar() { aberto = false; pauseGame(false); }

    void onUI(float dt) override
    {
        if (!aberto) return;
        const Vec2 t = screenSize();
        const float w = 360.f, h = 190.f, x = (t.x - w) / 2.f, y = (t.y - h) / 2.f;
        drawRect(0, 0, t.x, t.y, {0, 0, 0, 150});
        drawRect(x, y, w, h, {15, 15, 30, 245}, {230, 230, 255, 255}, 2.f);
        drawText("RELOGIO PARADO", x + 16, y + 12, {255, 220, 90, 255});
        char buf[8];
        std::snprintf(buf, sizeof buf, "%02d", hora);
        const float esc = canvas().textScale() * 4.f;
        const easyrpg::UiColor on{150, 255, 150, 255}, off{255, 255, 255, 255};
        drawText(buf, x + 70, y + 50, sel == 0 ? on : off, esc);
        drawText(":", x + 70 + esc * 13, y + 50, off, esc);
        std::snprintf(buf, sizeof buf, "%02d", minuto);
        drawText(buf, x + 70 + esc * 19, y + 50, sel == 1 ? on : off, esc);
        drawText(sel == 0 ? "^ horas v" : "^ minutos v", x + 70 + (sel == 0 ? 0.f : esc * 19), y + 50 + esc * 10, {200, 200, 220, 255});
        drawText("A/D escolhe  W/S muda  Enter confirma  Esc sai", x + 16, y + h - 26, {170, 170, 190, 255});

        const bool cima = keyDown(Key::W) || keyDown(Key::Up), baixo = keyDown(Key::S) || keyDown(Key::Down);
        const int d = passo(cima, baixo, dt);
        if (keyPressed(Key::A) || keyPressed(Key::Left)) sel = 0;
        if (keyPressed(Key::D) || keyPressed(Key::Right)) sel = 1;
        if (d != 0)
        {
            if (sel == 0) hora = (hora - 1 + d + 12) % 12 + 1;
            else minuto = (minuto + d + 60) % 60;
        }
        if (keyPressed(Key::Escape) || keyPressed(Key::Backspace)) { fechar(); return; }
        if (!keyPressed(Key::Enter)) return;
        fechar();
        if (hora == 3 && minuto == 7)
        {
            value("rel_" + id) = 1;
            playSound("blip.wav", 100.f, 1.4f);
            const int n = value("rel_oeste") + value("rel_praca") + value("rel_leste");
            if (n >= 3)
            {
                value("p_relogios") = 1;
                say("O relogio estremece e volta a andar. Tic. Tac.");
                say("Os tres relogios batem juntos. Um estalo seco ecoa pela vila: algo se soltou na casa leste.");
            }
            else
            {
                say("O relogio estremece e volta a andar. Tic. Tac.");
                message("Relogios acertados: " + std::to_string(n) + "/3", 4.f);
            }
        }
        else
        {
            playSound("blip.wav", 100.f, 0.6f);
            message("O relogio estala, mas nada acontece. A hora nao e essa.", 3.f);
        }
    }
};

EASYRPG_SCRIPT(Relogio)
