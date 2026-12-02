// CAPITULO 3 - CATACUMBA (cena "igreja_sub"). Puzzles novos, todos sincronizados na dupla (flags compartilhadas, objetos somem/abrem ao vivo):
//   1) 3 FRAGMENTOS DO SELO (selo_1..3, espalhados no salao sul)  -> abrem o PORTAO (portao_a/b) para o salao norte.
//   2) PLACA (placa_runas) diz a ordem das 4 RUNAS (runa_0..3 = vermelha, amarela, verde, roxa). Errar zera nos dois.
//   3) Runas certas abrem a SACRISTIA (porta_sacristia) onde esta o diario. Depois: diario -> nicho -> carta -> mina.
//   fluxo_cat mantem o OBJETIVO da tela. Sem acentos (a fonte nao tem).
#include <EasyRPG.hpp>
#include "Dupla.hpp"

namespace
{
class CatBase : public easyrpg::Script
{
protected:
    int selos() { int n = 0; for (int i = 1; i <= 3; ++i) n += value("cat_selo_" + std::to_string(i)) != 0; return n; }
};

// Objeto de examinar com [E]: so um "dono" mostra a dica por vez.
class Interagir : public CatBase
{
protected:
    static const void*& dono() { static const void* d = nullptr; return d; }
    bool perto_ = false;
    virtual void usar() = 0;
    virtual bool ativo() { return true; }
public:
    ~Interagir() override { if (dono() == this) dono() = nullptr; }
protected:
    void falar(const std::string& txt) { for (const auto& f : dupla::dividir(txt)) say(f.quem, f.texto); }

    void onStart() override { dono() = nullptr; hideText("dica"); }
    void onUpdate(float) override
    {
        const Sprite p = find("player");
        bool agora = false;
        if (p && ativo() && !dialogueOpen() && !gamePaused())
        {
            const Vec2 a = self.position(), q = p.position();
            const float dx = (a.x + 8.f) - (q.x + 8.f), dy = (a.y + 8.f) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 28.f * 28.f;
        }
        if (agora && !perto_ && !dono()) { dono() = this; perto_ = true; }
        if (!agora && perto_) { perto_ = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto_) return;
        showText("dica", "[E] Examinar", 8.f, 30.f);
        if (keyPressed(Key::E)) { hideText("dica"); usar(); }
    }
};

// ---- 1) fragmentos do selo
class Cap3Selo : public Interagir
{
    int n() const { const std::string s = self.entity().name(); return std::atoi(s.c_str() + s.find_last_of('_') + 1); }
    bool ativo() override { return !value("cat_selo_" + std::to_string(n())); }
    void usar() override
    {
        static const char* t[] = {
            "", "Atras da estante caida, preso entre dois livros apodrecidos, um pedaco de pedra com um olho gravado.^Mira: E metade de alguma coisa. Tem as bordas lisas, como se tivesse sido quebrado de proposito.",
            "Dentro da arca, sob um pano mofado, outro pedaco de pedra. Esse tem uma mao aberta gravada.^Aren: Um olho. Uma mao. Isto e um selo partido, Mi.",
            "Debaixo do caixao vazio, onde so alguem que soubesse olhar acharia. O ultimo pedaco: uma boca fechada.^Mira: Ver, fazer, calar. Quem quebrou isto sabia o que fazia."};
        value("cat_selo_" + std::to_string(n())) = 1;
        playSound("blip.wav", 100.f, 1.f + 0.2f * static_cast<float>(selos()));
        falar(t[std::clamp(n(), 1, 3)]);
        if (selos() >= 3) falar("O portao do salao norte range ao longe. Algo la dentro cedeu.");
        self.setVisible(false);
    }
    void onUpdate(float dt) override
    {
        if (value("cat_selo_" + std::to_string(n()))) { if (dono() == this) dono() = nullptr; self.setVisible(false); perto_ = false; hideText("dica"); self.destroy(); return; } // achado por mim ou pelo parceiro
        Interagir::onUpdate(dt);
    }
};

// ---- portao do salao norte e porta da sacristia: abrem ao vivo nos dois jogos
class Cap3Portao : public CatBase
{
    bool  aberto = false;
    float espera = 0.f;
    std::string flag() const { return self.entity().name() == "porta_sacristia" ? "cat_runas" : "cat_portao"; }
    bool liberado() { return flag() == "cat_runas" ? value("cat_runas") != 0 : selos() >= 3; }
    void abrir()
    {
        aberto = true;
        self.entity().setTexture("porta_lado_aberta.png");
        self.setSolid(false);
        if (flag() == "cat_portao") value("cat_portao") = 1;
        playSound("porta_bate.wav", 70.f, 0.8f);
    }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (!aberto && liberado()) abrir();
    }
    void onTouch(Sprite outro) override
    {
        if (aberto || outro.entity().name() != "player" || espera > 0.f || dialogueOpen()) return;
        espera = 2.5f;
        if (flag() == "cat_runas") message("Trancada por dentro. Ha runas apagadas no salao ao lado.", 3.f);
        else message("O portao esta selado por um disco partido. Faltam pedacos (" + std::to_string(selos()) + "/3).", 3.f);
    }
};

// ---- 2) placa com a ordem e as 4 runas
class Cap3Placa : public Interagir
{
    void usar() override
    {
        say("Na parede, uma placa de madeira roida, com versos riscados a faca:");
        say("\"A folha que cresce sobre os mortos. A noite que os cobre. O ouro que os compra. O sangue que os cobra. Acenda na ordem em que eles chegam.\"");
        if (!value("cat_placa"))
        {
            value("cat_placa") = 1;
            falar("Mira: Verde, roxo, amarelo, vermelho. A folha, a noite, o ouro, o sangue.^Aren: Voce decorou na primeira vez. Tudo bem, eu so decoro o seu rosto.");
        }
    }
};

class Cap3Runa : public easyrpg::Script
{
    const char* cor[4] = {"vermelha", "amarela", "verde", "roxa"};
    const int   ordem[4] = {2, 3, 1, 0};
    float espera = 0.f;
    int   visto = 0, pintada = -1;
    int  indice() const { const std::string n = self.entity().name(); return std::atoi(n.c_str() + n.find_last_of('_') + 1); }
    bool acesa(int i) { for (int k = 0; k < 4; ++k) if (ordem[k] == i) return k < value("cat_runa_prog"); return false; }
    void atualizar() { const int a = (value("cat_runas") != 0 || acesa(indice())) ? 1 : 0; if (a == pintada) return; pintada = a; self.entity().setTexture(std::string("gema_") + cor[indice()] + (a ? "_acesa.png" : ".png")); }
    void onStart() override { visto = value("cat_runa_reset"); atualizar(); }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (value("cat_runa_reset") != visto) { visto = value("cat_runa_reset"); value("cat_runa_prog") = 0; } // o parceiro errou
        atualizar();
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen() || value("cat_runas")) return;
        espera = 0.8f;
        if (!value("cat_placa")) { message("A runa esta fria. Ha uma inscricao em algum lugar do salao.", 3.f); return; }
        int& prog = value("cat_runa_prog");
        if (indice() == ordem[prog])
        {
            ++prog; atualizar(); playSound("blip.wav", 100.f, 1.f + 0.15f * static_cast<float>(prog));
            if (prog >= 4)
            {
                value("cat_runas") = 1;
                say("As quatro runas queimam juntas. Atras da parede, trincos antigos se soltam um a um.");
            }
        }
        else
        {
            prog = 0; visto = ++value("cat_runa_reset"); pintada = 0;
            playSound("blip.wav", 100.f, 0.5f);
            message("As runas se apagam. A ordem estava errada.", 3.f);
        }
    }
};

// ---- objetivo na tela (acompanha o progresso dos dois jogadores)
class Cap3Fluxo : public CatBase
{
    int estado = -1, ultimo = -1;
    void onUpdate(float) override
    {
        if (!value("cap3_intro_eu")) return; // espera a abertura terminar
        const int n = selos();
        if (ultimo >= 0 && n > ultimo && !dialogueOpen()) message("Fragmentos do selo: " + std::to_string(n) + "/3", 2.5f);
        ultimo = n;
        int e = 0;
        if (value("cap3_carta")) e = 5;
        else if (value("cap3_diario")) e = 4;
        else if (value("cat_runas")) e = 3;
        else if (value("cat_portao") || n >= 3) e = 2;
        if (e == estado && e != 0) return;
        static const char* t[] = {"", "", "Objetivo: decifre as runas do salao norte (procure uma inscricao)", "Objetivo: entre na sacristia e leia o diario",
                                  "Objetivo: busque a carta no nicho", "Objetivo: va a gruta da mina. O Eliseu pode estar vivo"};
        if (e == 0) { const std::string s = "Objetivo: ache os 3 fragmentos do selo (" + std::to_string(n) + "/3)"; if (estado == 0 && ultimo == n && s == ant) return; ant = s; estado = 0; showText("objetivo", s, 8.f, 8.f); return; }
        estado = e;
        showText("objetivo", t[e], 8.f, 8.f);
    }
    std::string ant;
};
} // namespace

EASYRPG_SCRIPT(Cap3Selo)
EASYRPG_SCRIPT(Cap3Portao)
EASYRPG_SCRIPT(Cap3Placa)
EASYRPG_SCRIPT(Cap3Runa)
EASYRPG_SCRIPT(Cap3Fluxo)
