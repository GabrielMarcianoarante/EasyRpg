// Tela de CONTROLES / tutorial dos botoes (com remapeamento) + salvamento em keys.cfg.
// Scripts que mostram a tela herdam de ControlesBase (em vez de easyrpg::Script) e chamam telaControles(dt, tutorial)
// no onUI ate ela devolver true. O jogo continua consultando as teclas "padrao" (W, E, I...): a engine troca pela
// tecla escolhida (Input::setBinding), entao nenhum outro script precisa mudar.
#pragma once
#include <EasyRPG.hpp>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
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
    static int& avisoIdx() { static int v = 1; return v; } // tamanho do aviso de interacao (acessibilidade)
    static float avisoEscala() { static const float e[4] = {0.9f, 1.15f, 1.5f, 2.f}; return e[std::clamp(avisoIdx(), 0, 3)]; }
    static const char* avisoNome() { static const char* n[4] = {"Pequeno", "Normal", "Grande", "Enorme"}; return n[std::clamp(avisoIdx(), 0, 3)]; }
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
        f << "aviso=" << avisoIdx() << "\n";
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
            if (linha.rfind("aviso=", 0) == 0) avisoIdx() = std::clamp(std::atoi(linha.c_str() + 6), 0, 3);
            else if (linha.rfind("tutorial=", 0) == 0) tutorialVisto() = linha.size() > 9 && linha[9] == '1';
            else if (linha.rfind("bind=", 0) == 0)
            {
                int pad = -1, fis = -1;
                if (std::sscanf(linha.c_str(), "bind=%d:%d", &pad, &fis) == 2 && fis >= 0 && fis < static_cast<int>(Key::Count))
                    for (size_t i = 0; i < acoes().size(); ++i)
                        if (static_cast<int>(acoes()[i].padrao) == pad) ligacoes()[i] = static_cast<Key>(fis);
            }
        }
        aplicarControles();
        setPromptScale(avisoEscala());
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
            const size_t N = A.size() + 1; // + a linha de acessibilidade (tamanho do aviso)
            if (keyPressed(Key::Up)) ctlSel = (ctlSel + N - 1) % N;
            if (keyPressed(Key::Down)) ctlSel = (ctlSel + 1) % N;
            if (ctlSel == A.size())
            {
                const int d = keyPressed(Key::Right) || keyPressed(Key::Enter) ? 1 : keyPressed(Key::Left) ? -1 : 0;
                if (d) { avisoIdx() = (avisoIdx() + d + 4) % 4; setPromptScale(avisoEscala()); }
            }
            else if (keyPressed(Key::Enter)) { ctlEsperando = true; return false; }
            if (keyPressed(Key::R)) { for (size_t i = 0; i < A.size(); ++i) ligacoes()[i] = A[i].padrao; avisoIdx() = 1; aplicarControles(); setPromptScale(avisoEscala()); }
            if (keyPressed(Key::Escape))
            {
                tutorialVisto() = true;
                salvarControles();
                return true;
            }
        }
        drawRect(0, 0, s.x, s.y, {8, 8, 16, 250});
        // Layout proporcional a tela: nada sai da area visivel, em qualquer tamanho de janela.
        const float rowH = std::min(24.f * e, s.y * 0.56f / static_cast<float>(A.size() + 1));
        const float re = std::max(1.f, std::floor(std::min(e, rowH / 16.f) * 2.f) / 2.f); // escala do texto das linhas
        auto centro = [&](const std::string& t, float y, float esc, easyrpg::UiColor c) {
            const float w1 = canvas().textWidth(t, 1.f);
            esc = std::min(esc, s.x * 0.92f / std::max(1.f, w1)); // encolhe se nao couber
            drawText(t, (s.x - w1 * esc) / 2.f, y, c, esc);
        };
        centro(tutorial ? "COMO JOGAR" : "CONTROLES", s.y * 0.05f, e * 2.f, {255, 220, 90, 255});
        centro("Voce pode trocar qualquer tecla. Setas escolhem, Enter muda.", s.y * 0.05f + e * 22.f, std::max(1.f, e * 0.9f), {170, 170, 190, 255});
        const float w = std::min(s.x * 0.84f, 460.f * e), x = (s.x - w) / 2.f, y0 = s.y * 0.22f;
        for (size_t i = 0; i <= A.size(); ++i)
        {
            const float y = y0 + rowH * static_cast<float>(i), ty = y + (rowH - 8.f * re) / 2.f - 1.f;
            const bool  sel = i == ctlSel, acess = i == A.size();
            if (sel) drawRect(x - 8.f, y, w + 16.f, rowH - 2.f, {50, 50, 90, 230}, {255, 220, 90, 255}, 1.f);
            drawText(acess ? "Tamanho do aviso (acessibilidade)" : A[i].nome, x, ty, sel ? easyrpg::UiColor{255, 255, 255, 255} : easyrpg::UiColor{200, 200, 215, 255}, re);
            const std::string v = acess ? std::string("< ") + avisoNome() + " >" : (sel && ctlEsperando) ? "aperte uma tecla..." : "[" + nomeTecla(ligacoes()[i]) + "]";
            drawText(v, x + w - canvas().textWidth(v, re), ty, (sel && ctlEsperando) ? easyrpg::UiColor{255, 220, 90, 255} : easyrpg::UiColor{160, 255, 160, 255}, re);
        }
        centro("Setas e Enter escolhem   |   R: voltar ao padrao", s.y * 0.82f, std::max(1.f, e * 0.9f), {170, 170, 190, 255});
        centro(tutorial ? "ESC: pular o tutorial e comecar" : "ESC: voltar", s.y * 0.91f, e * 1.2f, {255, 255, 255, 255});
        return false;
    }
};
