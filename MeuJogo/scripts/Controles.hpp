// Tela de CONTROLES / tutorial dos botoes (com remapeamento) + salvamento em keys.cfg.
// Scripts que mostram a tela herdam de ControlesBase (em vez de easyrpg::Script) e chamam telaControles(dt, tutorial)
// no onUI ate ela devolver true. O jogo continua consultando as teclas "padrao" (W, E, I...): a engine troca pela
// tecla escolhida (Input::setBinding), entao nenhum outro script precisa mudar.
#pragma once
#include <EasyRPG.hpp>
#include <cstdio>
#include <fstream>
#include <sstream>

class ControlesBase : public easyrpg::Script
{
protected:
    struct Acao { const char* nome; Key padrao; };

    static const std::vector<Acao>& acoes()
    {
        static const std::vector<Acao> a = {{"Andar para cima", Key::W},  {"Andar para a esquerda", Key::A}, {"Andar para baixo", Key::S},
                                            {"Andar para a direita", Key::D}, {"Interagir / examinar", Key::E}, {"Mochila", Key::I},
                                            {"Combinar itens", Key::C},       {"Pausa, pistas e papeis", Key::Tab}};
        return a;
    }
    static std::vector<Key>& ligacoes() // tecla fisica de cada acao
    {
        static std::vector<Key> l = [] { std::vector<Key> v; for (const auto& a : acoes()) v.push_back(a.padrao); return v; }();
        return l;
    }
    static bool& tutorialVisto() { static bool v = false; return v; }
    static bool& carregado() { static bool v = false; return v; }

    static std::string nomeTecla(Key k)
    {
        const int i = static_cast<int>(k);
        if (i <= static_cast<int>(Key::Z)) return std::string(1, static_cast<char>('A' + i));
        if (k >= Key::Num0 && k <= Key::Num9) return std::string(1, static_cast<char>('0' + (i - static_cast<int>(Key::Num0))));
        switch (k)
        {
        case Key::Up: return "Seta cima";   case Key::Down: return "Seta baixo"; case Key::Left: return "Seta esq.";
        case Key::Right: return "Seta dir."; case Key::Space: return "Espaco";    case Key::Enter: return "Enter";
        case Key::Escape: return "Esc";     case Key::Tab: return "Tab";          case Key::Backspace: return "Backspace";
        case Key::LeftShift: return "Shift esq."; case Key::RightShift: return "Shift dir.";
        case Key::LeftControl: return "Ctrl esq."; case Key::RightControl: return "Ctrl dir.";
        case Key::LeftAlt: return "Alt esq."; case Key::RightAlt: return "Alt dir.";
        default: return "F" + std::to_string(i - static_cast<int>(Key::F1) + 1);
        }
    }

    void aplicarControles()
    {
        auto& in = game().inputMutable();
        in.clearBindings();
        const auto& a = acoes();
        for (size_t i = 0; i < a.size(); ++i)
            if (ligacoes()[i] != a[i].padrao) in.setBinding(a[i].padrao, ligacoes()[i]);
    }

    void salvarControles()
    {
        std::ofstream f("keys.cfg");
        f << "tutorial=" << (tutorialVisto() ? 1 : 0) << "\n";
        for (size_t i = 0; i < acoes().size(); ++i)
            f << "bind=" << static_cast<int>(acoes()[i].padrao) << ":" << static_cast<int>(ligacoes()[i]) << "\n";
    }

    // Le keys.cfg uma vez por execucao e aplica as teclas escolhidas.
    void carregarControles()
    {
        if (carregado()) return;
        carregado() = true;
        std::ifstream f("keys.cfg");
        std::string linha;
        while (std::getline(f, linha))
        {
            if (linha.rfind("tutorial=", 0) == 0) tutorialVisto() = linha.size() > 9 && linha[9] == '1';
            else if (linha.rfind("bind=", 0) == 0)
            {
                int pad = -1, fis = -1;
                if (std::sscanf(linha.c_str(), "bind=%d:%d", &pad, &fis) == 2 && fis >= 0 && fis < static_cast<int>(Key::Count))
                    for (size_t i = 0; i < acoes().size(); ++i)
                        if (static_cast<int>(acoes()[i].padrao) == pad) ligacoes()[i] = static_cast<Key>(fis);
            }
        }
        aplicarControles();
    }

    void atribuir(size_t i, Key fisica)
    {
        auto& l = ligacoes();
        for (size_t j = 0; j < l.size(); ++j)
            if (j != i && l[j] == fisica) l[j] = l[i]; // troca com quem ja usava essa tecla
        l[i] = fisica;
        aplicarControles();
    }

    size_t ctlSel = 0;
    bool   ctlEsperando = false;

    // Desenha a tela. Devolve true quando o jogador fecha (Esc). tutorial=true: titulo "COMO JOGAR" e Esc = pular/comecar.
    bool telaControles(bool tutorial)
    {
        const Vec2  s = screenSize();
        const float e = std::max(1.f, canvas().textScale());
        const auto& A = acoes();
        if (ctlEsperando)
        {
            if (const auto k = game().input().firstRawPressed())
            {
                if (*k != Key::Enter) { if (*k != Key::Escape) atribuir(ctlSel, *k); ctlEsperando = false; }
            }
        }
        else
        {
            if (keyPressed(Key::Up)) ctlSel = (ctlSel + A.size() - 1) % A.size();
            if (keyPressed(Key::Down)) ctlSel = (ctlSel + 1) % A.size();
            if (keyPressed(Key::Enter)) { ctlEsperando = true; return false; }
            if (keyPressed(Key::R)) { for (size_t i = 0; i < A.size(); ++i) ligacoes()[i] = A[i].padrao; aplicarControles(); }
            if (keyPressed(Key::Escape))
            {
                tutorialVisto() = true;
                salvarControles();
                return true;
            }
        }
        drawRect(0, 0, s.x, s.y, {8, 8, 16, 250});
        auto centro = [&](const std::string& t, float y, float esc, easyrpg::UiColor c) {
            drawText(t, (s.x - canvas().textWidth(t, esc)) / 2.f, y, c, esc);
        };
        centro(tutorial ? "COMO JOGAR" : "CONTROLES", s.y * 0.05f, e * 2.f, {255, 220, 90, 255});
        centro("Voce pode trocar qualquer tecla. Setas escolhem, Enter muda.", s.y * 0.05f + e * 26.f, e, {170, 170, 190, 255});
        const float x = s.x * 0.2f, w = s.x * 0.6f, y0 = s.y * 0.24f, h = 24.f * e;
        for (size_t i = 0; i < A.size(); ++i)
        {
            const float y = y0 + h * static_cast<float>(i);
            const bool  sel = i == ctlSel;
            if (sel) drawRect(x - 8.f, y - 4.f, w + 16.f, h - 2.f, {50, 50, 90, 220}, {255, 220, 90, 255}, 1.f);
            drawText(A[i].nome, x, y, sel ? easyrpg::UiColor{255, 255, 255, 255} : easyrpg::UiColor{200, 200, 215, 255});
            const std::string v = (sel && ctlEsperando) ? "aperte uma tecla..." : "[" + nomeTecla(ligacoes()[i]) + "]";
            drawText(v, x + w - canvas().textWidth(v), y, (sel && ctlEsperando) ? easyrpg::UiColor{255, 220, 90, 255} : easyrpg::UiColor{160, 255, 160, 255});
        }
        const float yi = y0 + h * static_cast<float>(A.size()) + 10.f * e;
        centro("Enter: avancar as falas   |   as setas tambem movem o personagem", yi, e, {170, 170, 190, 255});
        centro("R: voltar ao padrao", yi + 18.f * e, e, {170, 170, 190, 255});
        centro(tutorial ? "ESC: pular o tutorial e comecar" : "ESC: voltar", s.y * 0.92f, e, {200, 200, 205, 255});
        return false;
    }
};
