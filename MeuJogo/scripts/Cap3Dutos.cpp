// CAPITULO 3 - OS DUTOS DOS OCULTISTAS (cena "dutos"). Entra-se pela passagem secreta da mina (aberta apos a morte de Helena).
// Fluxo: antecamara (anotacoes) -> duelo 1 -> salao das BRASAS (ordem da anotacao) -> porta -> salao das ALAVANCAS (puxar as duas juntas)
//        -> porta -> duelo 2 -> sala do ritual: cena + MESTRE DO CIRCULO (duelo 3) -> cena final -> "igreja3" (o padre).
// Tudo sincronizado: flags compartilhadas, objetos/portas mudam ao vivo, duelos e cutscenes nos dois jogos. Sem acentos (a fonte nao tem).
#include <EasyRPG.hpp>
#include "Cap3.hpp"
#include "Dupla.hpp"

namespace
{
using namespace cap3;

// ---- anotacoes (lore) espalhadas pelos dutos
class Cap3Lore : public easyrpg::Script
{
    static const void*& dono() { static const void* d = nullptr; return d; }
    bool perto = false;
    void falar(const std::string& txt) { for (const auto& f : dupla::dividir(txt)) say(f.quem, f.texto); }
    void onStart() override { dono() = nullptr; hideText("dica"); }
    void usar()
    {
        const std::string n = self.entity().name();
        if (n == "nota_1")
            falar("Mira: Mao Esquerda, Mao Direita... e a Cabeca? Ninguem pergunta quem e.^Aren: Estes dutos ligam a mina, a igreja e o cemiterio. Ele andava por baixo da gente.");
        else if (n == "nota_ordem")
        {
            say("Anotacao", "\"Para acender as brasas do salao leste, siga o que a pedra pede: PRIMEIRO A NOITE, DEPOIS O OURO, DEPOIS O SANGUE, POR FIM A FOLHA. Errou, apagou. Recomece e nao reze.\"");
            if (!value("duto_ordem")) { value("duto_ordem") = 1; falar("Mira: Noite, ouro, sangue, folha. Esta anotado.^Aren: Estranho. Ate o inimigo escreve instrucoes."); }
        }
        else if (n == "nota_2")
            falar("Aren: O padre velho nao morreu na igreja. Arrastaram ele pra ca.^Mira: Entao o Eliseu tambem passou por aqui, Ren.");
        else if (n == "nota_3")
            falar("Mira: Tres marcas no cemiterio. So mao de gente comum toca nelas.^Aren: Por isso trazem forasteiros. A gente nunca foi convidado, Mi. Foi escolhido.");
        else if (n == "nota_4")
            falar("Aren: O Mestre guarda a ultima porta. Diz aqui que ele nunca erra nomes.^Mira: Entao hoje a gente mente o nosso.");
    }
    void onUpdate(float) override
    {
        const Sprite p = find("player");
        bool agora = false;
        if (p && !dialogueOpen() && !gamePaused())
        {
            const Vec2 a = self.position(), q = p.position();
            const float dx = (a.x + 8.f) - (q.x + 8.f), dy = (a.y + 8.f) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 28.f * 28.f;
        }
        if (agora && !perto && !dono()) { dono() = this; perto = true; }
        if (!agora && perto) { perto = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto) return;
        showText("dica", "[E] Ler", 8.f, 30.f);
        if (keyPressed(Key::E)) { hideText("dica"); usar(); }
    }
};

// ---- brasas: 0 vermelha, 1 amarela, 2 verde, 3 roxa. Ordem: noite(roxa) ouro(amarela) sangue(vermelha) folha(verde)
class Cap3Brasa : public easyrpg::Script
{
    const char* cor[4] = {"vermelha", "amarela", "verde", "roxa"};
    const int   ordem[4] = {3, 1, 0, 2};
    float espera = 0.f;
    int   visto = 0, pintada = -1;
    int  indice() const { const std::string n = self.entity().name(); return std::atoi(n.c_str() + n.find_last_of('_') + 1); }
    bool acesa(int i) { for (int k = 0; k < 4; ++k) if (ordem[k] == i) return k < value("duto_bprog"); return false; }
    void atualizar() { const int a = (value("duto_brasas") != 0 || acesa(indice())) ? 1 : 0; if (a == pintada) return; pintada = a; self.entity().setTexture(std::string("gema_") + cor[indice()] + (a ? "_acesa.png" : ".png")); }
    void onStart() override { visto = value("duto_breset"); atualizar(); }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (value("duto_breset") != visto) { visto = value("duto_breset"); value("duto_bprog") = 0; }
        atualizar();
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen() || value("duto_brasas")) return;
        espera = 0.8f;
        if (!value("duto_ordem")) { message("A brasa esta apagada. Em algum lugar ha uma anotacao sobre a ordem.", 3.f); return; }
        int& prog = value("duto_bprog");
        if (indice() == ordem[prog])
        {
            ++prog; atualizar(); playSound("blip.wav", 100.f, 1.f + 0.15f * static_cast<float>(prog));
            if (prog >= 4) { value("duto_brasas") = 1; say("As quatro brasas ardem juntas. Em algum ponto do duto, uma tranca de ferro desliza."); }
        }
        else { prog = 0; visto = ++value("duto_breset"); pintada = 0; playSound("blip.wav", 100.f, 0.5f); message("As brasas morrem. A ordem estava errada.", 3.f); }
    }
};

// ---- alavancas cooperativas: as duas precisam ser puxadas em ate 6 s (dupla: um em cada; solo: corra de uma a outra)
class Cap3Alavanca : public easyrpg::Script
{
    static float* tempo() { static float t[2] = {0.f, 0.f}; return t; }
    static const void*& dono() { static const void* d = nullptr; return d; }
    bool perto = false;
    int  n() const { const std::string s = self.entity().name(); return std::atoi(s.c_str() + s.find_last_of('_') + 1) & 1; }
    void onStart() override { dono() = nullptr; hideText("dica"); tempo()[0] = tempo()[1] = 0.f; }
    void onUpdate(float dt) override
    {
        Game::NetMsg m;
        while (netTake(m, "alav")) tempo()[m.a & 1] = 6.f; // o parceiro puxou a dele
        if (n() == 0) { for (int i = 0; i < 2; ++i) if (tempo()[i] > 0.f) tempo()[i] -= dt; }
        if (!value("duto_alav") && tempo()[0] > 0.f && tempo()[1] > 0.f)
        {
            value("duto_alav") = 1;
            playSound("porta_bate.wav", 80.f, 0.7f);
            message("Duas travas cedem ao mesmo tempo. A porta do duto oeste destrancou!", 3.5f);
        }
        const bool ligada = value("duto_alav") || tempo()[n()] > 0.f;
        self.entity().setTexture(ligada ? "chave.png" : "chave_ferrugem.png");
        const Sprite p = find("player");
        bool agora = false;
        if (p && !value("duto_alav") && !dialogueOpen() && !gamePaused())
        {
            const Vec2 a = self.position(), q = p.position();
            const float dx = (a.x + 8.f) - (q.x + 8.f), dy = (a.y + 8.f) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 28.f * 28.f;
        }
        if (agora && !perto && !dono()) { dono() = this; perto = true; }
        if (!agora && perto) { perto = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto) return;
        showText("dica", "[E] Puxar alavanca", 8.f, 30.f);
        if (keyPressed(Key::E))
        {
            tempo()[n()] = 6.f;
            netSend("alav", n());
            playSound("blip.wav", 100.f, 0.8f);
            message(online() ? "Alavanca puxada. A outra tambem precisa ser puxada AGORA." : "Alavanca puxada. Corra e puxe a outra em 6 segundos!", 3.f);
        }
    }
};

// ---- portas: porta_duto_1 (brasas), porta_duto_2 (alavancas). Abrem ao vivo nos dois jogos.
class Cap3PortaD : public easyrpg::Script
{
    bool  aberta = false;
    float espera = 0.f;
    std::string flag() const { return self.entity().name().find("_1") != std::string::npos ? "duto_brasas" : "duto_alav"; }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (!aberta && value(flag())) { aberta = true; self.entity().setTexture("porta_lado_aberta.png"); self.setSolid(false); playSound("porta_bate.wav", 60.f, 0.9f); }
    }
    void onTouch(Sprite outro) override
    {
        if (aberta || outro.entity().name() != "player" || espera > 0.f || dialogueOpen()) return;
        espera = 2.5f;
        message(flag() == "duto_brasas" ? "Trancada. No salao, quatro brasas apagadas esperam uma ordem." : "Trancada por duas travas. Ha duas alavancas longe uma da outra.", 3.f);
    }
};

// ---- abertura do capitulo nos dutos (uma vez por jogador)
class Cap3DutoIntro : public Cinema
{
    bool iniciou = false;
    void onUpdate(float) override
    {
        if (iniciou || value("duto_in_eu")) return;
        iniciou = true;
        std::vector<Slide> s = {Cartao("OS DUTOS", "SOB A MINA"),
            N("A rocha cedeu com o ultimo suspiro do Discipulo. Do outro lado, um corredor cavado a mao. Cheiro de cera e de ferro.", nullptr, nullptr, 2, 2)};
        for (const auto& f : dupla::dividir("Mira: Eles cavaram isto por baixo da vila inteira.^Aren: Entao a gente desce. Fica perto de mim."))
            s.push_back(S(f.quem, f.texto, nullptr, nullptr, 0, 1));
        tocar(s, [this] { value("duto_in_eu") = 1; });
    }
    void onUI(float dt) override { cinemaUI(dt); }
};

// ---- o Mestre do Circulo se apresenta (antes do duelo 3)
class Cap3DutoBoss : public Cinema
{
    bool  tocou = false;
    void onUpdate(float) override
    {
        if (tocou || value("duto_boss_eu") || cinemaAtivo() || dialogueOpen() || !value("duto_d2")) return;
        const Sprite p = find("player");
        if (!p) return;
        const Vec2 a = self.position(), q = p.position();
        if (std::hypot(a.x - q.x, a.y - q.y) > 64.f) return;
        tocou = true;
        std::vector<Slide> s = {
            N("A sala do ritual. Um circulo de velas negras, um pentagrama riscado no chao, e no centro, de costas, alguem de capuz.", nullptr, nullptr, 0, 1),
            S("Mestre do Circulo", "Aren. Mira. Chegaram mais longe que a viuva, mais longe que o Eliseu.", "ocultista.png", nullptr, 1, 1),
            S("Mestre do Circulo", "Eu cuido da ultima porta ha vinte anos. Ninguem passou. Nem o padre velho, que me pediu o nome e eu dei: Ninguem.", "ocultista.png", nullptr, 0, 1),
            S("Mira", "O senhor guardou a porta. Para quem?", "ocultista.png", "retrato_mira.png", 0, 1),
            S("Mestre do Circulo", "Para o que vem depois de mim. Mas ele prefere quando os dois chegam de pe. Entao, de pe.", "ocultista_rosto.png", nullptr, 2, 1),
            N("As velas se apagaram de uma vez. Quando voltaram, o capuz estava de frente para os dois.", nullptr, nullptr, 3, 2)};
        tocar(s, [this] { value("duto_boss_eu") = 1; });
    }
    void onUI(float dt) override { cinemaUI(dt); }
};

// ---- fim do capitulo nos dutos: sobem para a igreja
class Cap3DutoFim : public Cinema
{
    bool tocou = false;
    void onUpdate(float) override
    {
        if (tocou || !value("duto_d3") || value("duto_fim_eu") || dialogueOpen() || cinemaAtivo()) return;
        tocou = true;
        std::vector<Slide> s = {
            N("O Mestre se desfez em po e cera. Atras dele, uma parede de ossos cedeu sozinha.", nullptr, nullptr, 3, 2),
            N("Do outro lado, um salao inteiro. Era o chao da vila. Embaixo das casas, das hortas e da praca estavam os moradores que a vila disse que tinham ido embora.", nullptr, nullptr, 2, 1)};
        for (const auto& f : dupla::dividir("Mira: Eles nao sumiram. Foram colocados aqui.^Aren: Um por noite. Vinte anos de noites.^Mira: Ren... aquele ali, sentado, ainda segura uma marmita."))
            s.push_back(S(f.quem, f.texto, nullptr, nullptr, 0, 1));
        s.push_back(Cartao("EMBAIXO DA VILA", "ONDE ELA ENTERRA O QUE ESQUECE", 2));
        tocar(s, [this] { value("duto_fim_eu") = 1; });
    }
    void onUI(float dt) override { cinemaUI(dt); }
};

// ---- objetivo na tela
class Cap3FluxoD : public easyrpg::Script
{
    int estado = -1;
    void onUpdate(float) override
    {
        if (!value("duto_in_eu")) return;
        int e = 0;
        if (value("duto_d3")) e = 6;
        else if (value("duto_d2")) e = 5;
        else if (value("duto_alav")) e = 4;
        else if (value("duto_brasas")) e = 3;
        else if (value("duto_d1")) e = 2;
        else if (value("duto_ordem")) e = 1;
        if (e == estado) return;
        estado = e;
        static const char* t[] = {"Objetivo: reviste a antecamara (ha uma anotacao sobre o ritual)", "Objetivo: siga o duto leste", "Objetivo: acenda as 4 brasas do salao (veja a anotacao)",
                                  "Objetivo: puxem as duas alavancas juntos (ate 6 s entre uma e outra)", "Objetivo: siga o duto oeste ate a sala do ritual",
                                  "Objetivo: enfrente o Mestre do Circulo", "Objetivo: examine o salao dos corpos"};
        showText("objetivo", t[e], 8.f, 8.f);
    }
};

// ---- passagem na mina: abre depois da morte da viuva
class Cap3Passagem : public easyrpg::Script
{
    float espera = 0.f;
    void onStart() override { self.entity().setVisible(value("cap3_passagem") != 0); }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (value("cap3_passagem") && !self.entity().visible()) { self.entity().setVisible(true); playSound("porta_bate.wav", 80.f, 0.6f); }
    }
    void onTouch(Sprite outro) override
    {
        if (!value("cap3_passagem") || outro.entity().name() != "player" || dialogueOpen() || espera > 0.f) return;
        espera = 3.f;
        changeScene("dutos", "entrada_dutos");
    }
};
} // namespace

EASYRPG_SCRIPT(Cap3Lore)
EASYRPG_SCRIPT(Cap3Brasa)
EASYRPG_SCRIPT(Cap3Alavanca)
EASYRPG_SCRIPT(Cap3PortaD)
EASYRPG_SCRIPT(Cap3DutoIntro)
EASYRPG_SCRIPT(Cap3DutoBoss)
EASYRPG_SCRIPT(Cap3DutoFim)
EASYRPG_SCRIPT(Cap3FluxoD)
EASYRPG_SCRIPT(Cap3Passagem)
