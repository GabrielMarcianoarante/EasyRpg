// PUBLICO (cena "mansao_bd_interior"): interior da mansao do braco direito.
// Fluxo: ler o DIARIO (biblioteca) -> acender as 3 VELAS do salao na ordem do diario -> o ESCRITORIO abre -> ler a CARTA (fim do cap. 2).
// Nada aqui fala sozinho: so reage ao que o jogador toca ou examina.
#include <EasyRPG.hpp>
#include "Dupla.hpp"

namespace
{
const char* const kExterior = "mansao_bd";

class MansaoBDInt_Intro : public easyrpg::Script
{
    int estado = -1;
    void onStart() override
    {
        if (!value("mbdi_visto"))
        {
            value("mbdi_visto") = 1;
            value("fuga_int") = 1; // dispara a fuga do ocultista (Ocultista.cpp); as quests comecam depois dela
        }
    }
    void onUpdate(float) override
    {
        if (value("fuga_int") == 1) return; // durante a fuga nada de objetivo na tela
        int e = 0;
        if (value("cap2_fim")) e = 8;
        else if (value("bd_open_ChaveCapela")) e = 7;
        else if (inventory().has("ChaveCapela")) e = value("bd_estudo") ? 6 : 5;
        else if (value("bd_open_ChaveQuarto")) e = 4;
        else if (inventory().has("ChaveQuarto")) e = 3;
        else if (value("bd_open_ChaveCozinha")) e = 2;
        else if (inventory().has("ChaveCozinha")) e = 1;
        if (e == estado) return;
        estado = e;
        static const char* t[] = {"Objetivo: reviste a biblioteca e o salao de jantar", "Objetivo: abra a porta da cozinha (salao, lado oeste)",
                                  "Objetivo: reviste a cozinha", "Objetivo: abra o quarto (salao, lado leste)", "Objetivo: reviste o quarto",
                                  "Objetivo: acenda as velas do salao (veja o diario) e entre no escritorio", "Objetivo: abra a porta da capela (pelo escritorio)",
                                  "Objetivo: va ao altar da capela", "Fim do capitulo 2 (por enquanto)"};
        showText("objetivo", t[e], 8.f, 8.f);
    }
};

// Diario na biblioteca: guarda a ordem das velas.
class DiarioBD : public easyrpg::Script
{
    static const void*& dono() { static const void* d = nullptr; return d; }
    bool perto = false;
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
        if (!perto || !keyPressed(Key::E)) return;
        say("Pagina do diario do mordomo: \"O ajudante exigiu a luz do salao em ordem. Primeiro a vela do LESTE, depois a do OESTE, por ultimo a do MEIO (a que fica ao lado da porta do escritorio). Qualquer outra ordem, e o escritorio nao responde.\"");
        if (!value("bd_diario"))
        {
            value("bd_diario") = 1;
            for (const auto& f : dupla::dividir("Mira: Leste, oeste, meio. Anotado.^Aren: Voce anota ate ordem de vela. Eu te amo, Mi."))
                say(f.quem, f.texto);
        }
    }
};

// Tres velas no salao. 0 = oeste, 1 = meio, 2 = leste. Ordem certa: leste, oeste, meio.
class VelaBD : public easyrpg::Script
{
    const int ordem[3] = {2, 0, 1};
    float espera = 0.f;
    int indice() const { const std::string n = self.entity().name(); return std::atoi(n.c_str() + n.find_last_of('_') + 1); }
    void pintar(int i, bool acesa) { Sprite v = find("vela_" + std::to_string(i)); if (v) v.entity().setTexture(acesa ? "vela.png" : "vela_apagada.png"); }
    bool acesa(int i) { for (int k = 0; k < value("bd_vela_prog"); ++k) if (ordem[k] == i) return true; return false; }
    int  erroVisto = 0, pintada = -1;
    void onStart() override { erroVisto = value("bd_vela_erro"); atualizar(); }
    void atualizar()
    {
        const int acende = (value("bd_estudo") != 0 || acesa(indice())) ? 1 : 0;
        if (acende != pintada) { pintada = acende; pintar(indice(), acende != 0); }
    }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (value("bd_vela_erro") != erroVisto) { erroVisto = value("bd_vela_erro"); value("bd_vela_prog") = 0; } // o parceiro errou a ordem
        atualizar(); // reflete as velas acesas pelo parceiro
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen() || value("bd_estudo")) return;
        espera = 0.8f;
        if (!value("bd_diario")) { message("O pavio esta seco. Talvez haja uma instrucao em algum lugar.", 3.f); return; }
        int& prog = value("bd_vela_prog");
        const int i = indice();
        if (i == ordem[prog])
        {
            ++prog; pintar(i, true); playSound("blip.wav", 100.f, 1.f + 0.15f * static_cast<float>(prog));
            if (prog >= 3)
            {
                value("bd_estudo") = 1;
                Sprite porta = find("porta_estudio");
                if (porta) { porta.entity().setTexture("porta_estudio_aberta.png"); porta.setSolid(false); }
                say("Um estalo seco atras da parede. As portas do escritorio se abrem sozinhas.");
            }
        }
        else
        {
            prog = 0; erroVisto = ++value("bd_vela_erro"); playSound("blip.wav", 100.f, 0.5f);
            for (int k = 0; k < 3; ++k) pintar(k, false);
            pintada = 0;
            message("As chamas morrem de uma vez. A ordem estava errada.", 3.f);
        }
    }
};

class PortaEstudioBD : public easyrpg::Script
{
    float espera = 0.f;
    bool aberta = false;
    void abrir() { aberta = true; self.entity().setTexture("porta_estudio_aberta.png"); self.setSolid(false); }
    void onStart() override { if (value("bd_estudo")) abrir(); }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (!aberta && value("bd_estudo")) abrir(); // o parceiro acendeu as velas: abre aqui tambem
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f || value("bd_estudo")) return;
        espera = 3.f;
        if (!value("bd_porta_vista"))
        {
            value("bd_porta_vista") = 1;
            say("A porta do escritorio nao tem fechadura. Ao lado, tres castiais apagados esperam no salao.");
        }
        else
            message("Sem fechadura. So as tres velas do salao.", 3.f);
    }
};

// Carta no altar da capela: fim do capitulo 2.
class CartaBD : public easyrpg::Script
{
    static constexpr float kCartao = 6.f;
    static const void*& dono() { static const void* d = nullptr; return d; }
    bool  perto = false, pendente = false;
    float cartao = -1.f;

    void onStart() override { dono() = nullptr; hideText("dica"); }
    void onUpdate(float) override
    {
        const Sprite p = find("player");
        bool agora = false;
        if (p && !dialogueOpen() && !gamePaused() && value("bd_open_ChaveCapela"))
        {
            const Vec2 a = self.position(), q = p.position();
            const float dx = (a.x + 8.f) - (q.x + 8.f), dy = (a.y + 8.f) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 26.f * 26.f;
        }
        if (agora && !perto && !dono()) { dono() = this; perto = true; }
        if (!agora && perto) { perto = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto || !keyPressed(Key::E)) return;
        say("Sobre o altar, uma carta com a letra do padre: \"J., os dois forasteiros ja passaram pelo cemiterio. Deixe a porta aberta e as velas para eles. Quero ve-los chegar ate o fim. -- P.\"");
        if (!value("cap2_fim_eu"))
        {
            value("cap2_fim_eu") = 1;
            value("cap2_fim") = 1;
            for (const auto& f : dupla::dividir("Mira: A porta aberta, a chave no poco, as velas... tudo foi preparado para a gente.^Aren: Entao a gente ja estava no roteiro dele. Hoje eu quero escrever o meu.^Mira: Olha o rodape da carta: \"P.S. Que ninguem desca a catacumba sob o altar da igreja.\" Ele nos mostrou onde NAO ir.^Aren: Ninguem proibe o que nao esconde nada. A gente volta a igreja agora."))
                say(f.quem, f.texto);
            pendente = true;
        }
    }
    void onUI(float dt) override
    {
        if (pendente && !dialogueOpen()) { pendente = false; pauseGame(true); cartao = 0.f; }
        if (cartao < 0.f) return;
        cartao += dt;
        const Vec2  s = screenSize();
        const float f = cartao < 1.f ? cartao : (cartao > kCartao - 1.f ? kCartao - cartao : 1.f);
        const auto  a = static_cast<std::uint8_t>(std::clamp(f, 0.f, 1.f) * 255.f);
        drawRect(0, 0, s.x, s.y, {0, 0, 0, a});
        const float e = std::max(1.f, canvas().textScale());
        auto centro = [&](const std::string& t, float y, float esc, easyrpg::UiColor c) { drawText(t, (s.x - canvas().textWidth(t, esc)) / 2.f, y, c, esc); };
        centro("CAPITULO 2 CONCLUIDO", s.y * 0.40f, e * 2.f, {200, 200, 205, a});
        centro("A HISTORIA CONTINUA...", s.y * 0.40f + e * 34.f, e * 2.f, {200, 60, 60, a});
        if (cartao >= kCartao || keyPressed(Key::Enter)) { cartao = -1.f; pauseGame(false); value("cap3") = 1; changeScene("igreja_sub"); }
    }
};

// Porta lateral trancada: "PortaChave_<Item>_<n>". Abre ao encostar com o item (o item some da mochila).
class PortaChaveBD : public easyrpg::Script
{
    float espera = 0.f;
    std::string item;
    bool aberta = false;
    void abrir() { aberta = true; self.entity().setTexture("porta_lado_aberta.png"); self.setSolid(false); }
    void onStart() override
    {
        const std::string n = self.entity().name();
        const auto a = n.find('_'), b = n.find_last_of('_');
        item = n.substr(a + 1, b - a - 1);
        if (value("bd_open_" + item)) abrir();
    }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (!aberta && !item.empty() && value("bd_open_" + item)) abrir(); // o parceiro abriu: abre aqui tambem, na hora
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f || value("bd_open_" + item)) return;
        espera = 1.2f;
        if (inventory().has(item))
        {
            inventory().remove(item);
            value("bd_open_" + item) = 1;
            playSound("blip.wav", 100.f, 0.6f);
            abrir();
            message("A chave gira. A porta cede.", 2.5f);
            return;
        }
        if (!value("bd_vista_" + item)) { value("bd_vista_" + item) = 1; say("Trancada. A fechadura e pequena e antiga. A chave deve estar em algum canto da casa."); }
        else message("Trancada.", 2.f);
    }
};

class MansaoBDInt_Saida : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen()) return;
        changeScene(kExterior, "entrada_porta");
    }
};
} // namespace

EASYRPG_SCRIPT(MansaoBDInt_Intro)
EASYRPG_SCRIPT(DiarioBD)
EASYRPG_SCRIPT(VelaBD)
EASYRPG_SCRIPT(PortaEstudioBD)
EASYRPG_SCRIPT(PortaChaveBD)
EASYRPG_SCRIPT(CartaBD)
EASYRPG_SCRIPT(MansaoBDInt_Saida)
