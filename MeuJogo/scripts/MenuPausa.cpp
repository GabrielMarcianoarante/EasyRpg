// Menu de pausa. Tab abre: Voltar ao jogo / Estatisticas / Sair do jogo. Esc fecha.
// Fica numa entidade "menu_pausa" em cada cena. Mouse tambem funciona.
// As estatisticas usam numeros compartilhados (value): stat_npcs, stat_exame, stat_baus, stat_itens, lugar_<cena>.
#include <EasyRPG.hpp>
#include "Pistas.hpp"
#include "Controles.hpp"

class MenuPausa : public ControlesBase
{
    // Totais do capitulo 1 (atualize ao adicionar coisas novas).
    static constexpr int kNpcs = 13, kPapeis = 23, kExame = 177, kBaus = 4;

    easyrpg::Menu menu;
    int           painel = 0; // 0 nenhum, 1 estatisticas, 2 pistas, 3 papeis

    int papeisLidos()
    {
        int t = 0;
        for (int i = 1; i <= kPapeis; ++i) t += value("papel_" + std::to_string(i)) ? 1 : 0;
        return t;
    }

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
        carregarControles();
        hideText("dica");
        menu.title("PAUSA").items({"Voltar ao jogo", "Pistas", "Papeis lidos", "Estatisticas", "Controles", "Sair do jogo"});
        int& v = value("lugar_" + game().scene().name()); // marca a cena como visitada
        v = 1;
    }

    void abrir()  { menu.show(); painel = 0; pauseGame(true); }
    void fechar() { menu.hide(); painel = 0; pauseGame(false); }

    static std::string frac(int a, int b) { return std::to_string(a) + " / " + std::to_string(b); }

    std::vector<std::string> quebrar(const std::string& t, float larg)
    {
        std::vector<std::string> linhas;
        std::string linha, palavra;
        auto soltar = [&] {
            if (palavra.empty()) return;
            const std::string teste = linha.empty() ? palavra : linha + " " + palavra;
            if (canvas().textWidth(teste) > larg && !linha.empty()) { linhas.push_back(linha); linha = palavra; }
            else linha = teste;
            palavra.clear();
        };
        for (const char c : t) { if (c == ' ') soltar(); else palavra += c; }
        soltar();
        if (!linha.empty()) linhas.push_back(linha);
        return linhas;
    }

    // Lista de textos (pistas ou papeis) numa folha. Retorna true quando o jogador pede para voltar.
    float rolagem = 0.f;
    bool folha(const std::string& titulo, const std::vector<std::pair<std::string, std::string>>& itens, float dt)
    {
        const Vec2  t = screenSize();
        const float w = t.x * 0.8f, h = t.y * 0.88f, x = (t.x - w) / 2.f, y = (t.y - h) / 2.f;
        drawRect(0, 0, t.x, t.y, {0, 0, 0, 150});
        drawRect(x, y, w, h, {15, 15, 30, 245}, {230, 230, 255, 255}, 2.f);
        drawText(titulo, x + 16, y + 12, {255, 220, 90, 255});
        // monta as linhas e rola com W/S ou setas (segure para andar rapido)
        struct Lin { std::string txt; float x; easyrpg::UiColor cor; float h; };
        std::vector<Lin> lin;
        for (const auto& it : itens)
        {
            if (!it.first.empty()) lin.push_back({it.first, 20.f, {150, 255, 150, 255}, 18.f});
            for (const std::string& l : quebrar(it.second, w - 50)) lin.push_back({l, 28.f, {255, 255, 255, 255}, 16.f});
            lin.push_back({"", 0.f, {}, 10.f});
        }
        float total = 0.f;
        for (const auto& l : lin) total += l.h;
        const float topo = y + 40, vis = h - 40.f - 30.f, maxRol = std::max(0.f, total - vis);
        if (keyDown(Key::S) || keyDown(Key::Down)) rolagem += 260.f * dt;
        if (keyDown(Key::W) || keyDown(Key::Up)) rolagem -= 260.f * dt;
        rolagem = std::clamp(rolagem, 0.f, maxRol);
        if (itens.empty()) drawText("Nada por aqui ainda. Explore a vila.", x + 20, topo, {170, 170, 190, 255});
        float ly = topo - rolagem;
        for (const auto& l : lin)
        {
            if (!l.txt.empty() && ly >= topo - 1.f && ly + l.h <= topo + vis + 2.f) drawText(l.txt, x + l.x, ly, l.cor);
            ly += l.h;
        }
        if (maxRol > 0.f) // barra de rolagem
        {
            drawRect(x + w - 10, topo, 4, vis, {50, 50, 80, 255});
            drawRect(x + w - 10, topo + (vis - vis * vis / total) * (rolagem / maxRol), 4, vis * vis / total, {230, 230, 255, 255});
            drawText("W/S: rolar", x + w - 110, y + h - 22, {170, 170, 190, 255});
        }
        drawText("Enter / Esc para voltar", x + 16, y + h - 22, {170, 170, 190, 255});
        return keyPressed(Key::Escape) || keyPressed(Key::Enter) || keyPressed(Key::Tab) || keyPressed(Key::Backspace);
    }

    void onUI(float dt) override
    {
        if (!menu.open())
        {
            value("tempo_ms") += static_cast<int>(dt * 1000.f);
            if (keyPressed(Key::Tab))
                abrir();
            return;
        }

        if (painel == 4)
        {
            if (telaControles(false)) painel = 0;
            return;
        }

        if (painel == 2 || painel == 3)
        {
            std::vector<std::pair<std::string, std::string>> itens;
            if (painel == 2)
            {
                for (const auto& p : pistas::todas())
                    if (value(std::string("pista_") + p.id)) itens.push_back({p.titulo, p.texto});
                if (value("p_relogios")) itens.push_back({"Relogios", "Os tres relogios foram acertados em 3:07."});
            }
            else
                for (size_t i = 0; i < pistas::papeis().size(); ++i)
                    if (value("papel_" + std::to_string(i + 1))) itens.push_back({"Papel " + std::to_string(i + 1), pistas::papeis()[i]});
            if (folha(painel == 2 ? "PISTAS DOS PUZZLES" : "PAPEIS LIDOS", itens, dt)) { painel = 0; rolagem = 0.f; }
            return;
        }
        if (painel == 1)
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
                {"Papeis encontrados", frac(std::min(papeisLidos(), kPapeis), kPapeis)},
                {"Objetos examinados", frac(std::min(value("stat_exame"), kExame), kExame)},
                {"Baus abertos", frac(std::min(value("stat_baus"), kBaus), kBaus)},
                {"Lugares visitados", frac(lugares(), 12)},
                {"Puzzles resolvidos", frac(pistas::puzzlesResolvidos(value("p_relogios"), value("p_cofre"), value("p_grade"), value("p_combinou"), value("p_estranho")), 5)},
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
                painel = 0;
            return;
        }

        switch (menu.run(game()))
        {
        case 0: case easyrpg::Menu::kCancel: fechar(); break;
        case 1: painel = 2; break;
        case 2: painel = 3; break;
        case 3: painel = 1; break;
        case 4: painel = 4; ctlSel = 0; ctlEsperando = false; break;
        case 5: quitGame(); break;
        default: break;
        }
        if (keyPressed(Key::Tab) && menu.open())
            fechar();
    }
};

EASYRPG_SCRIPT(MenuPausa)
