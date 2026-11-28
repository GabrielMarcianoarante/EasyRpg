// Menu de pausa. Tab abre: Voltar ao jogo / Estatisticas / Sair do jogo. Esc fecha.
// Fica numa entidade "menu_pausa" em cada cena. Mouse tambem funciona.
// As estatisticas usam numeros compartilhados (value): stat_npcs, stat_exame, stat_baus, stat_itens, lugar_<cena>.
#include <EasyRPG.hpp>

class MenuPausa : public easyrpg::Script
{
    // Totais do capitulo 1 (atualize ao adicionar coisas novas).
    static constexpr int kNpcs = 13, kPapeis = 12, kExame = 99, kBaus = 4;

    easyrpg::Menu menu;
    bool          painel = false;

    int lugares()
    {
        static const char* cenas[] = {"mansao", "vila_praca", "vila_esquerda", "vila_direita", "casa_esq_1", "casa_esq_2",
                                      "casa_dir_1", "casa_dir_2", "casa_esq_3", "casa_dir_3", "casa_praca_1", "casa_praca_2"};
        int n = 0;
        for (const char* c : cenas) n += value(std::string("lugar_") + c) ? 1 : 0;
        return n;
    }

    void onStart() override
    {
        self.setSolid(false);
        hideText("dica");
        menu.title("PAUSA").items({"Voltar ao jogo", "Estatisticas", "Sair do jogo"});
        int& v = value("lugar_" + game().scene().name()); // marca a cena como visitada
        v = 1;
    }

    void abrir()  { menu.show(); painel = false; pauseGame(true); }
    void fechar() { menu.hide(); painel = false; pauseGame(false); }

    static std::string frac(int a, int b) { return std::to_string(a) + " / " + std::to_string(b); }

    void onUI(float dt) override
    {
        if (!menu.open())
        {
            value("tempo_ms") += static_cast<int>(dt * 1000.f);
            if (keyPressed(Key::Tab))
                abrir();
            return;
        }

        if (painel)
        {
            const Vec2  t = screenSize();
            const float w = t.x * 0.75f, h = t.y * 0.85f, x = (t.x - w) / 2.f, y = (t.y - h) / 2.f;
            drawRect(0, 0, t.x, t.y, {0, 0, 0, 150});
            drawRect(x, y, w, h, {15, 15, 30, 240}, {230, 230, 255, 255}, 2.f);
            drawText("ESTATISTICAS - CAPITULO 1", x + 16, y + 12, {255, 220, 90, 255});
            const int seg = value("tempo_ms") / 1000;
            const std::string tempo = std::to_string(seg / 60) + "min " + std::to_string(seg % 60) + "s";
            const std::vector<std::pair<std::string, std::string>> linhas = {
                {"NPCs com quem falou", frac(std::min(value("stat_npcs"), kNpcs), kNpcs)},
                {"Papeis encontrados", frac(std::min(inventory().count("Papel"), kPapeis), kPapeis)},
                {"Objetos examinados", frac(std::min(value("stat_exame"), kExame), kExame)},
                {"Baus abertos", frac(std::min(value("stat_baus"), kBaus), kBaus)},
                {"Lugares visitados", frac(lugares(), 12)},
                {"Classe", value("classe") == 1 ? "Mago" : value("classe") == 2 ? "Guerreiro" : value("classe") == 3 ? "Arqueiro" : "-"},
                {"Moedas (guarde para depois)", std::to_string(inventory().count("Moeda"))},
                {"Itens coletados", std::to_string(value("stat_itens"))},
                {"Tempo de jogo", tempo}};
            float ly = y + 48;
            for (const auto& l : linhas)
            {
                drawText(l.first, x + 20, ly);
                drawText(l.second, x + w - 140, ly, {160, 255, 160, 255});
                ly += 22;
            }
            const float bx = x + w - 110, by = y + h - 40, bw = 94, bh = 26;
            const Vec2  m = uiMouse();
            const bool  sobre = m.x >= bx && m.x <= bx + bw && m.y >= by && m.y <= by + bh;
            drawRect(bx, by, bw, bh, sobre ? easyrpg::UiColor{60, 90, 60, 255} : easyrpg::UiColor{35, 35, 60, 255},
                     {230, 230, 255, 255}, 1.f);
            drawText("Voltar", bx + 22, by + 8);
            if (keyPressed(Key::Escape) || keyPressed(Key::Enter) || keyPressed(Key::Tab) ||
                (sobre && game().input().wasMousePressed(MouseButton::Left)))
                painel = false;
            return;
        }

        switch (menu.run(game()))
        {
        case 0: case easyrpg::Menu::kCancel: fechar(); break;
        case 1: painel = true; break;
        case 2: quitGame(); break;
        default: break;
        }
        if (keyPressed(Key::Tab) && menu.open())
            fechar();
    }
};

EASYRPG_SCRIPT(MenuPausa)
