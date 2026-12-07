// CAPITULO 3 - "O PADRE". Fluxo linear (flags em value()):
//   fim do cap. 2 (CartaBD) -> cena "igreja_sub" (Cap3Intro, diario, nicho, carta de Eliseu, flashback)
//   -> cena "mina" (entregar a carta a viuva -> cutscene da morte dela) -> cena "igreja3" (revelacao do padre) -> "cemiterio".
// Edite so os textos. Sem acentos (a fonte nao tem).
#include <EasyRPG.hpp>
#include "Cap3.hpp"
#include "Dupla.hpp"

namespace
{
using namespace cap3;

// "Mira: fala^Aren: fala" -> slides (sem sprite, ou com os sprites dados)
std::vector<Slide> D(const std::string& txt, const char* img = nullptr, const char* img2 = nullptr, int fundo = 0)
{
    std::vector<Slide> v;
    for (const auto& f : dupla::dividir(txt)) v.push_back(S(f.quem, f.texto, img, img2, 0, fundo));
    return v;
}
void juntar(std::vector<Slide>& a, const std::vector<Slide>& b) { a.insert(a.end(), b.begin(), b.end()); }

// ---------------------------------------------------------------- igreja_sub
class Cap3Intro : public Cinema
{
    bool iniciou = false;
    void onUpdate(float) override
    {
        if (iniciou || !value("cap3") || value("cap3_intro_eu")) return;
        iniciou = true;
        value("viuva_mina") = 1; // a viuva ja esta na mina
        std::vector<Slide> s = {Cartao("CAPITULO 3", "O PADRE"),
            N("Voltaram a igreja ainda de madrugada. No bolso de Mira, a carta do padre, e a linha que ele nao devia ter escrito: que ninguem desca a catacumba."),
            N("Atras do altar, uma laje solta. Embaixo dela, degraus que ninguem pisa ha vinte anos."),
            N("Na mina, a viuva espera. Na janela dela, uma lamparina acesa ha vinte anos.", nullptr, nullptr, 0, 2),
            N("O ar da catacumba cheira a cera velha e a terra molhada. Em algum lugar, uma gota cai. Conta o tempo como quem espera.", nullptr, nullptr, 2, 2),
            N("Nas paredes, nomes riscados a faca. Todos de gente que desceu e nao subiu.", nullptr, nullptr, 0, 1)};
        juntar(s, D("Mira: Ele nos proibiu a catacumba por escrito. Ninguem proibe o que nao esconde nada.^Aren: Entao e la que a resposta esta.^Mira: O coveiro disse que o caixao do padre velho pesava como uma pena.^Aren: Enterraram um caixao vazio. E o padre novo ja estava na igreja antes de a terra assentar.^Mira: Quem esconde um corpo sempre deixa o motivo. Vamos achar."));
        tocar(s, [this] { value("cap3_intro") = 1; value("cap3_intro_eu") = 1; showText("objetivo", "Objetivo: descubra o que aconteceu com o padre velho", 8.f, 8.f); });
    }
    void onUI(float dt) override { cinemaUI(dt); }
};

// Objetos da catacumba: "nicho_1" e "diario_1".
class Cap3Obj : public Cinema
{
    std::string chave;
    bool perto = false, pendente = false;
    static const void*& dono() { static const void* d = nullptr; return d; }

    void onStart() override
    {
        dono() = nullptr; hideText("dica");
        chave = self.entity().name();
        chave = chave.substr(0, chave.find('_'));
    }

    void falar(const std::string& txt) { for (const auto& f : dupla::dividir(txt)) say(f.quem, f.texto); }

    void usar()
    {
        if (chave == "nicho")
        {
            if (!value("cap3_diario"))
                falar("Um nicho de pedra com o nome ANSELMO gravado a faca. Vazio. A poeira do fundo nunca foi tocada.^Mira: Nunca houve corpo aqui.^Aren: Entao onde ele esta?");
            else if (!value("cap3_carta"))
            {
                falar("Sob a laje do nicho, embrulhada em pano encerado, uma carta. A letra e tremida.");
                inventory().add("CartaEliseu", 1, "papel.png");
                value("cap3_carta") = 1;
                falar("Eliseu: \"Helena. Se o padre te deu isto, eu nao voltei. Nao fugi. Escreve isso onde puder.\"");
                falar("Eliseu: \"Deixei o pao na marmita. Quero dividir com voce quando eu chegar. Se endurecer, voce ri de mim.\"");
                falar("Eliseu: \"Deixa a lamparina na janela. Eu sempre acho o caminho de casa quando tem luz. Teu, Eliseu.\"");
                
                
                falar("Mira: Ele ainda estava pensando no jantar.^Aren: E ela deixou a luz acesa vinte anos por causa disso. Se nao ha corpo, pode nao haver morte. A gruta da mina e o unico lugar que falta.^Mira: Nao crie esperanca, Ren.^Aren: Ja criei.");
                showText("objetivo", "Objetivo: va a gruta da mina. O Eliseu pode estar vivo", 8.f, 8.f);
            }
            else falar("O nicho vazio. Nem a poeira restou.");
        }
        else if (chave == "diario")
        {
            int& pg = value("cap3_pg");
            if (value("cap3_diario_eu")) { say("Diario", "A ultima pagina termina no meio de uma frase: \"Perdoe-me, Senhor, por nao saber rezar mais\""); return; }
            if (pg == 0)
                say("Anselmo", "O Eliseu voltou da mina branco como cal. Viu um circulo e velas pretas. Mandei ele esquecer. Ele nao esqueceu.");
            else if (pg == 1)
                say("Anselmo", "Chamam-se Braco Direito. Querem a Reliquia que a vila guarda sem saber. Escondi o fragmento atras de quatro gemas.");
            else
            {
                say("Anselmo", "Levaram o Eliseu para a cripta. Vou atras. Se algo vier usando meu rosto, desconfie: ele nunca erra o nome de ninguem. Eu erro sempre. A carta esta sob a laje.");
                value("cap3_diario") = 1; value("cap3_diario_eu") = 1;
                pendente = true;
                netSend("cap3_flash"); // o parceiro tambem ve o flashback
            }
            ++pg;
        }
    }

    std::vector<Slide> flashback()
    {
        std::vector<Slide> s = {Cartao("VINTE ANOS ATRAS", "A NOITE DO RITUAL"),
            Video("cap3_ritual", 888, 12.f), // cutscene em video do ritual na floresta
            S("Anselmo", "Eliseu, volta pra casa. Isso nao e coisa de mineiro.", "padre.png", "fantasma.png", 0, 3),
            S("Eliseu", "Padre, eu so tenho uma coisa que vale o risco. Ela esta em casa, com a lamparina acesa.", "padre.png", "fantasma.png", 0, 3),
            S("???", "A Reliquia, padre. Ou o homem.", "ocultista.png", nullptr, 1, 1),
            S("Eliseu", "Nao entrega, padre.", "fantasma.png", nullptr, 0, 1),
            N("Eliseu entrou no circulo por conta propria. Ninguem esperava. Nem os ocultistas.", "fantasma.png", nullptr, 2, 1),
            N("O circulo fechou errado. Algo atravessou e olhou em volta, procurando um rosto.", nullptr, nullptr, 3, 2),
            N("A pedra tremeu. As velas pretas se viraram todas para o mesmo lado, como flores para o sol errado.", nullptr, nullptr, 2, 1),
            N("Eliseu caiu. O padre o arrastou para dentro da pedra antes que a coisa o notasse. Foi o ultimo ato de Anselmo.", "padre.png", nullptr, 0, 1),
            N("Quando ele se virou, havia um padre de pe na porta. Sorrindo. Anselmo nunca soube que o proprio rosto podia sorrir assim.", "padre.png", "ocultista_rosto.png", 1, 1)};
        juntar(s, D("Aren: Entao o padre novo...^Mira: Nao e padre. E o que sai quando o circulo abre. Um impostor que se veste de gente.^Aren: E a Helena passou vinte anos se confessando com ele.^Mira: Os ossos acorrentados na mina... eram do Anselmo.", nullptr, nullptr, 2));
        return s;
    }

    void onUpdate(float) override
    {
        Game::NetMsg m;
        if (netTake(m, "cap3_flash") && !value("cap3_flash_eu")) pendente = true; // o parceiro leu o fim do diario
        if (pendente && !dialogueOpen())
        {
            pendente = false;
            if (!value("cap3_flash_eu")) { value("cap3_flash_eu") = 1; tocar(flashback(), [] {}); } // uma vez so por jogador
        }
        const Sprite p = find("player");
        bool agora = false;
        if (p && !dialogueOpen() && !gamePaused() && !cinemaAtivo())
        {
            const Vec2 a = self.position(), q = p.position();
            const float dx = (a.x + 8.f) - (q.x + 8.f), dy = (a.y + 8.f) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 26.f * 26.f;
        }
        if (agora && !perto && !dono()) { dono() = this; perto = true; }
        if (!agora && perto) { perto = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto) return;
        showText("dica", "[E] Examinar", 8.f, 30.f);
        if (keyPressed(Key::E)) usar();
    }
    void onUI(float dt) override { cinemaUI(dt); }
};

class Cap3Saida : public easyrpg::Script
{
    float espera = 0.f;
    void onUpdate(float dt) override { if (espera > 0.f) espera -= dt; }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f) return;
        espera = 2.f;
        if (!value("cap3_carta")) { message("Ainda nao. A resposta esta aqui embaixo.", 3.f); return; }
        changeScene("mina", "entrada_mina");
    }
};

// Cena "mina": ao chegar com a carta, mostra de novo o objetivo e o motivo da viagem (o objetivo some a cada troca de cena).
class Cap3MinaObj : public easyrpg::Script
{
    void onStart() override
    {
        if (!value("cap3_carta") || value("cap3_viuva")) return;
        { Sprite v = find("ViuvaMina"); if (v) { v.setVisible(false); v.setSolid(false); } } // Helena so aparece la embaixo
        showText("objetivo", "Objetivo: procure o Eliseu no fundo da gruta", 8.f, 8.f);
        if (value("cap3_mina_vista")) return;
        value("cap3_mina_vista") = 1;
        for (const auto& f : dupla::dividir("Mira: A marmita dele. A picareta. Tudo no lugar, como se ele tivesse saido agora.^Aren: Ele esta aqui, Mi. Eu sinto.^Mira: Ren... a poeira em cima da marmita tem vinte anos."))
            say(f.quem, f.texto);
    }
};

class Cap3Trancada : public easyrpg::Script
{
    float espera = 0.f;
    void onUpdate(float dt) override { if (espera > 0.f) espera -= dt; }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f) return;
        espera = 3.f;
        message("A porta nao abre. Atras do altar, um orgao toca sozinho.", 3.f);
    }
};
} // namespace

EASYRPG_SCRIPT(Cap3Intro)
EASYRPG_SCRIPT(Cap3Obj)
EASYRPG_SCRIPT(Cap3Saida)
EASYRPG_SCRIPT(Cap3Trancada)
EASYRPG_SCRIPT(Cap3MinaObj)
