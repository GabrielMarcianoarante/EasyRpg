// PUBLICO (cena "Mansao Braco Direito"): exterior da propriedade do braco direito do padre.
//   MansaoBD_Intro    : fala de chegada e objetivo na tela.
//   MansaoBD_Porta    : porta principal trancada. Abre com "ChaveMansao" (escondida na propriedade).
//   MansaoBD_Interior : soleira da porta aberta. kInterior fica VAZIO ate o interior existir (proxima etapa).
//   MansaoBD_Saida    : portao sul, volta para o caminho (cena "vila2").
#include <EasyRPG.hpp>
#include "Dupla.hpp"

namespace
{
const char* const kCena = "mansao_bd";
// Quando o interior for criado, ponha aqui o nome da cena. O jogador volta para a entidade "entrada_porta" desta cena.
const char* const kInterior = "mansao_bd_interior";

} // namespace

namespace
{
class MansaoBD_Intro : public easyrpg::Script
{
    int estado = -1;
    void onStart() override
    {
        if (!value("mbd_visto"))
        {
            value("mbd_visto") = 1;
            say("Narrador", "No fim da estrada, uma mansao isolada. Uma luz bruxuleia no andar de cima. Alguem esta em casa.");
            say(dupla::kJ2, "E aqui que ele mora. O ajudante que nos deu as armas era o braco direito do padre o tempo todo.");
            say(dupla::kJ1, "Entao ele sabe de tudo. A porta deve estar aberta para quem e bem-vindo, certo?");
            say(dupla::kJ2, "Ren. Olha o portao. Esse convite nao era para a gente.");
        }
    }
    void onUpdate(float) override
    {
        const int e = value("mbd_porta") ? 2 : (inventory().has("ChaveMansao") ? 1 : 0);
        if (e == estado) return;
        estado = e;
        showText("objetivo", e == 2 ? "Objetivo: entre na mansao" : (e == 1 ? "Objetivo: use a chave na porta principal" : "Objetivo: ache um jeito de entrar na mansao"), 8.f, 8.f);
    }
};

class MansaoBD_Porta : public easyrpg::Script
{
    float espera = 0.f;
    bool  aberta = false;
    void abrir()
    {
        aberta = true;
        self.entity().setTexture("porta_mansao_bd_aberta.png");
        self.setSolid(false);
    }
    void onStart() override { if (value("mbd_porta")) abrir(); }
    void onUpdate(float dt) override
    {
        if (espera > 0.f) espera -= dt;
        if (!aberta && value("mbd_porta")) abrir(); // o parceiro abriu: abre aqui tambem, na hora
    }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f || value("mbd_porta")) return;
        espera = 1.2f;
        if (inventory().has("ChaveMansao"))
        {
            inventory().remove("ChaveMansao");
            value("mbd_porta") = 1;
            playSound("blip.wav", 100.f, 0.6f);
            abrir();
            say("A chave gira com um estalo seco. A porta se abre sozinha, devagar, soltando um ar frio e doce.");
            say(dupla::kJ1, "Fique perto de mim, Mi.");
            say(dupla::kJ2, "Sempre estou, Ren. Quem esta no escuro aqui e ele.");
            return;
        }
        if (!value("mbd_porta_vista"))
        {
            value("mbd_porta_vista") = 1;
            say("A porta principal esta trancada. A fechadura e antiga e enorme.");
            say("Ha um bilhete pregado na madeira: \"A chave dorme onde a agua ainda mora. J.\"");
            say(dupla::kJ2, "Fonte seca nao conta. Procure algo com agua de verdade.");
            say(dupla::kJ1, "Eu procuro. Voce anota.");
        }
        else
            message("Trancada. \"A chave dorme onde a agua ainda mora.\"", 3.f);
    }
};

class MansaoBD_Interior : public easyrpg::Script
{
    float espera = 0.f;
    void onUpdate(float dt) override { if (espera > 0.f) espera -= dt; }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f || !value("mbd_porta")) return;
        espera = 4.f;
        if (kInterior[0] != '\0') { changeScene(kInterior, "entrada_externa"); return; }
        say("Do outro lado da porta, so escuridao e o cheiro de cera velha.");
        say("(O interior da mansao sera liberado na proxima etapa do jogo.)");
        // empurra o jogador de volta para os degraus
        const Sprite p = find("player"), v = find("entrada_porta");
        if (p && v) { Sprite q = p; q.setPosition(v.position()); }
    }
};

class MansaoBD_Saida : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen()) return;
        changeScene("vila2", "entrada_norte");
    }
};
} // namespace

EASYRPG_SCRIPT(MansaoBD_Intro)
EASYRPG_SCRIPT(MansaoBD_Porta)
EASYRPG_SCRIPT(MansaoBD_Interior)
EASYRPG_SCRIPT(MansaoBD_Saida)
