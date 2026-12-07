// CUTSCENES NO MAPA do capitulo 3 (motor: Roteiro.hpp). Edite so textos e coordenadas. Sem acentos (a fonte nao tem).
//   Cap3Viuva (cena "mina")   : Helena acha o Eliseu e e morta pelos ocultistas.
//   Cap3Padre (cena "igreja3"): o padre cai a mascara; as velas se apagam; fim do capitulo 3.
#include <EasyRPG.hpp>
#include "Roteiro.hpp"

namespace
{
using namespace roteiro;

class Cap3Viuva : public CenaMapa
{
    Sprite hel, eli, hf, o[3], faca, corte, barr, sangue, gota[3], jog;
    bool   remoto = false;

    void onStart() override
    {
        if (value("cap3_viuva")) { Sprite v = find("ViuvaMina"); if (v) { v.setVisible(false); v.setSolid(false); } }
    }

    void poca(int est, const Vec2& c) // estagio 1..4: a poca cresce
    {
        static const float W[4] = {10, 18, 28, 38}, H[4] = {6, 9, 13, 17};
        const int i = std::clamp(est, 1, 4) - 1;
        if (!sangue) { sangue = spawn("sangue_cena", "sangue_poca_1.png", c.x, c.y); sangue.setLayer(9); }
        sangue.entity().setTexture("sangue_poca_" + std::to_string(i + 1) + ".png");
        sangue.setPosition(c.x - W[i] / 2.f, c.y - H[i] / 2.f);
    }

    void cena()
    {
        hel = find("ViuvaMina");
        jog = find("player");
        const Sprite marca = find("marca_eliseu_1");
        const Vec2 M = marca ? marca.position() : Vec2{464.f, 288.f};
        const Vec2 W = hel.position(), P = jog ? jog.position() : Vec2{W.x, W.y + 40.f};
        const Vec2 Hh{M.x - 6.f, M.y + 26.f}; // onde Helena fica, de frente para o Eliseu

        eli = spawn("eliseu_cena", "eliseu.png", M.x - 22.f, M.y + 14.f); eli.setVisible(false);
        for (int i = 0; i < 3; ++i) { o[i] = spawn("ocu_cena_" + std::to_string(i), "ocultista.png", W.x + 230.f, Hh.y - 30.f + 22.f * i); o[i].setVisible(false); }
        atores_ = {&hel, &eli, &o[0], &o[1], &o[2]};
        const Vec2 L{Hh.x + 30.f, Hh.y + 6.f};

        roteiro({
            faz([this] { fade_ = 1.f; }),
            camera(W.x, W.y - 10.f),
            anim(&fade_, 0.f, 1.2f),
            fala("", "Helena nao leu a carta de uma vez. Leu uma linha, parou, leu outra. Como quem come devagar para nao acabar."),
            fala("Helena", "\"Nao fugi.\" ...Ele escreveu que nao fugiu."),
            fala("Helena", "O padre dizia que ele tinha ido embora. Que homem nenhum aguenta mina e mulher. Vinte anos, eu quase acreditei."),
            fala("Helena", "Mas a lamparina eu nunca deixei apagar. Nao sei por que. Teimosia, acho."),
            fala("Helena", "Eu vou te achar, Eliseu. Ja demorei demais."),
            camera(M.x, M.y + 30.f),
            anda(&hel, Hh.x, Hh.y, 24.f),
            faz([this] { tremor_ = 4.f; som(100.f, 0.35f); eli.setVisible(true); }), // a pedra cede
            esperar(1.2f),
            fala("", "Atras da pedra, um capacete amarelo. E uma marmita de lata, com um nome riscado na tampa."),
            anda(&hel, Hh.x - 10.f, Hh.y - 4.f, 14.f),
            fala("Helena", "Voce nao comeu o pao."),
            fala("Eliseu", "Era o ultimo que voce fez. Eu ia dividir com voce."),
            fala("Helena", "Entao divide."),
            fala("", "Ela partiu o pao em dois. Virou po entre os dedos. Comeu a metade dela assim mesmo."),
            fala("Eliseu", "Voce demorou."),
            fala("Helena", "Voce tambem. Eu tinha feito o jantar."),
            fala("Eliseu", "Esfriou?"),
            fala("Helena", "Esfriou. Faz vinte anos que esfriou."),
            falas("Aren: A gente nao devia estar aqui.^Mira: Shh. Ninguem devia."),
            esperar(0.6f),
            // ---- os ocultistas chegam pelo leste
            faz([this, P] { for (auto& s : o) s.setVisible(true); som(100.f, 0.5f); flashR_ = 0.6f;
                            barr = spawn("barreira_cena", "barreira.png", P.x - 16.f, P.y - 22.f); barr.setLayer(60); }),
            camera(Hh.x + 20.f, Hh.y),
            junto({anda(&o[0], L.x, L.y, 60.f), anda(&o[1], L.x + 12.f, L.y + 26.f, 60.f), anda(&o[2], L.x + 40.f, L.y - 16.f, 60.f)}),
            fala("???", "A senhora esta mexendo nos mortos do padre."),
            fala("Helena", "Nao sao dele. Este aqui e meu."),
            anda(&hel, Hh.x - 2.f, Hh.y + 2.f, 20.f),
            fala("???", "Nao e pessoal, velha. Nunca e. Os meninos podem ficar e ver. O padre gosta de plateia."),
            falas("Aren: Mira, a barreira... eu nao consigo passar!^Mira: Nem eu. Ren, eu nao consigo."),
            fala("Helena", "Meninos. Nao desviem o olho. Alguem precisa saber que ele nao fugiu."),
            // ---- a faca
            faz([this, L] { faca = spawn("faca_cena", "faca.png", L.x - 8.f, L.y - 6.f); faca.setLayer(80); som(60.f, 1.6f); }),
            esperar(1.1f),
            anda(&o[0], Hh.x + 14.f, Hh.y + 6.f, 95.f),
            // ---- CUTSCENE EM VIDEO: o jogo pausa, o padre mata a viuva, e a gente volta para a mina
            anim(&fade_, 1.f, 0.7f),
            video("cap3_final", 1116, 12.f),
            faz([this] { fade_ = 1.f; }),
            anim(&fade_, 0.f, 0.9f),
            faz([this, Hh] {
                flashR_ = 1.f; tremor_ = 6.f; som(100.f, 0.3f);
                corte = spawn("corte_cena", "corte.png", Hh.x - 6.f, Hh.y - 8.f); corte.setLayer(90);
                faca.setPosition(Hh.x + 12.f, Hh.y + 6.f);
                hel.entity().setTexture("viuva_caida.png"); hel.setPosition(Hh.x - 4.f, Hh.y + 4.f);
                atores_.erase(atores_.begin()); hel.setLayer(11);
                poca(1, {Hh.x + 6.f, Hh.y + 16.f});
            }),
            esperar(0.3f),
            faz([this, Hh] {
                corte.destroy();
                for (int i = 0; i < 3; ++i) { gota[i] = spawn("gota_cena_" + std::to_string(i), "gota.png", Hh.x + 12.f + 7.f * i, Hh.y + 10.f + 5.f * (i % 2)); gota[i].setLayer(10); }
            }),
            esperar(0.7f), faz([this, Hh] { poca(2, {Hh.x + 6.f, Hh.y + 16.f}); som(50.f, 0.5f); }),
            esperar(0.8f), faz([this, Hh] { poca(3, {Hh.x + 6.f, Hh.y + 16.f}); som(50.f, 0.45f); }),
            esperar(1.0f), faz([this, Hh] { poca(4, {Hh.x + 6.f, Hh.y + 16.f}); som(50.f, 0.4f); }),
            esperar(0.8f),
            anda(&eli, Hh.x - 14.f, Hh.y + 4.f, 18.f),
            fala("", "Nao houve grito. So a marmita, rolando devagar pelo chao de pedra, ate parar no sangue."),
            fala("???", "Digam ao padre... nao. Digam voces mesmos. Ele esta na igreja. Ele ja sabe o nome de voces."),
            faz([this] { barr.destroy(); }),
            junto({anda(&o[0], Hh.x + 230.f, Hh.y + 6.f, 55.f), anda(&o[1], Hh.x + 230.f, Hh.y + 30.f, 55.f), anda(&o[2], Hh.x + 230.f, Hh.y - 16.f, 55.f)}),
            faz([this, Hh] {
                for (auto& s : o) s.destroy();
                hf = spawn("helena_ghost", "helena_fantasma.png", Hh.x - 2.f, Hh.y - 6.f); hf.setLayer(120);
                eli.setLayer(120); atores_.clear(); som(80.f, 1.8f);
            }),
            // ---- as duas luzes se encontram e sobem
            junto({anda(&hf, Hh.x - 8.f, Hh.y - 10.f, 14.f), anda(&eli, Hh.x - 24.f, Hh.y - 10.f, 14.f)}),
            fala("", "Entre a poeira, duas luzes se encontraram. Uma pegou a mao da outra, como quem atravessa a rua."),
            junto({anda(&hf, Hh.x - 10.f, M.y - 40.f, 16.f), anda(&eli, Hh.x - 26.f, M.y - 40.f, 16.f), anim(&flashB_, 0.8f, 3.5f)}),
            fala("", "Subiram juntas pela rocha. Pela primeira vez em vinte anos, nenhum dos dois tinha pressa."),
            faz([this] { hf.destroy(); eli.destroy(); flashB_ = 0.f; }),
            camera(Hh.x, Hh.y + 20.f),
            falas("Aren: Eu nao desviei o olho.^Mira: Eu sei. Eu tambem nao.^Aren: Alguem precisa lembrar deles.^Mira: Entao a gente lembra. E depois a gente acaba com ele."),
            faz([this] { inventory().add("Marmita do Eliseu", 1, "papel.png"); message("Voce pegou a Marmita do Eliseu. O pao ainda esta la.", 4.f); }),
            anim(&fade_, 1.f, 1.5f),
            fala("", "Na vila, numa janela do canto oeste, a lamparina de oleo se apagou sozinha. Pela primeira vez em vinte anos, ninguem esperava ninguem."),
            fala("", "O caminho de volta a igreja foi o mais longo de suas vidas."),
        }, [this] {
            value("cap3_viuva") = 1;
            Sprite v = find("ViuvaMina"); if (v) { v.setVisible(false); v.setSolid(false); }
            value("cap3_passagem") = 1; // a rocha onde o Eliseu esperava se abre: passagem para os dutos dos ocultistas
            showText("objetivo", "Objetivo: entre na passagem que se abriu na rocha", 8.f, 8.f);
            message("Atras do lugar onde o Eliseu esperava, a rocha se abriu. Um duto escuro desce.", 5.f);
        });
    }

    void onUpdate(float dt) override
    {
        Game::NetMsg m;
        if (netTake(m, "viuva_") && !value("cap3_viuva")) { value("cap3_viuva_gatilho") = 1; remoto = true; }
        if (!value("cap3_viuva_gatilho") && !rodando_) remoto = false;
        if (!rodando_ && value("cap3_viuva_gatilho") && !value("cap3_viuva") && !dialogueOpen() && !gamePaused())
        {
            value("cap3_viuva_gatilho") = 0;
            if (!remoto) netSend("viuva_cena"); // o parceiro tambem assiste
            cena();
        }
        tick(dt);
    }
    void onUI(float dt) override { ui(dt); }
};

class Cap3Final : public CenaMapa
{
    Sprite eli, hel, pad, jog;

    void cena()
    {
        jog = find("player");
        const Vec2 P = jog ? jog.position() : Vec2{64.f, 120.f};
        const Vec2 E{P.x - 48.f, P.y - 36.f};
        const Vec2 K{E.x + 24.f, E.y + 14.f};
        eli = spawn("eliseu_ossos", "esqueleto.png", E.x, E.y);
        hel = spawn("helena_f", "viuva.png", P.x + 110.f, P.y + 50.f); hel.setVisible(false);
        pad = spawn("padre_f", "padre.png", P.x + 150.f, P.y + 50.f); pad.setVisible(false);
        atores_ = {&eli, &hel, &pad};
        roteiro({
            camera(E.x, E.y),
            fala("", "Estava sentado, encostado na parede, como quem espera alguem chegar para o jantar."),
            falas("Mira: A alianca no dedo. O mesmo desenho da marca na rocha.^Aren: A marmita. Vinte anos e ele nao largou.^Mira: Era ele, Ren. Desde o primeiro dia era ele.^Aren: ...Eu sei."),
            faz([this, P] { hel.setVisible(true); hel.setPosition(P.x + 110.f, P.y + 50.f); som(40.f, 0.6f); }),
            fala("", "Passos no duto. Alguem descia devagar, com uma lamparina de oleo na mao."),
            camera(K.x + 20.f, K.y),
            anda(&hel, K.x + 34.f, K.y + 6.f, 22.f),
            fala("Helena", "A lamparina nunca me levou a lugar nenhum. Hoje, pela primeira vez, ela puxou."),
            fala("Helena", "Eliseu. Voce trouxe o pao."),
            fala("", "Ela nao chorou. Ajoelhou ao lado dele e abriu a marmita, como se ele ainda fosse comer."),
            faz([this, P] { pad.setVisible(true); pad.setPosition(P.x + 150.f, P.y + 50.f); som(70.f, 0.4f); }),
            fala("Padre", "Vinte anos de lamparina. Eu devia ter apagado essa luz na primeira noite."),
            fala("Helena", "O senhor disse que ele tinha fugido."),
            fala("Padre", "Disse. A esperanca e um bom calmante, Helena. So que a dose acabou."),
            fala("Aren", "Afaste-se dela."),
            fala("Padre", "Nao grite, Aren. Eu so vim buscar a luz."),
            anda(&pad, K.x + 48.f, K.y + 6.f, 30.f),
            faz([this] { flashR_ = 1.f; tremor_ = 9.f; som(100.f, 0.25f); hel.entity().setTexture("viuva_caida.png"); }),
            esperar(1.4f),
            fala("", "Nao houve grito. So a lamparina, rolando pelo chao ate se apagar nos ossos dele. Os dois ficaram juntos no escuro."),
            fala("Padre", "Viram? Cumpri o que ela pediu. Ficaram juntos."),
            faz([this] { flashR_ = 1.f; tremor_ = 7.f; som(100.f, 0.3f); pad.entity().setTexture("ocultista.png"); }),
            anim(&fade_, 0.5f, 1.f),
            fala("???", "Existem tres marcas escondidas na gruta do cemiterio. Quando as tres brilharem, a pedra abre, e o que eu sou cruza de uma vez."),
            fala("???", "Eu nao posso toca-las. Voces podem. Voces sempre chegam ate o fim."),
            faz([this] { tremor_ = 5.f; som(100.f, 0.25f); }), esperar(1.0f),
            faz([this] { tremor_ = 5.f; som(100.f, 0.25f); }), esperar(1.0f),
            fala("", "Acima deles, o sino da igreja tocou tres vezes. Quando o eco parou, o padre ja nao estava la."),
            faz([this] { pad.setVisible(false); }),
            falas("Aren: A lamparina dela se apagou. Eu quero ver a dele apagar tambem.^Mira: Ele nos deixou vivos de proposito. Quer que a gente abra a gruta.^Aren: Entao a gente abre. E depois acaba com ele."),
            anim(&fade_, 1.f, 1.5f),
            cartao("CAPITULO 3 CONCLUIDO", "O FIM COMECA", 4.5f),
            cartao("CAPITULO 4", "A GRUTA DO CEMITERIO", 4.5f),
        }, [this] {
            value("cap3_fim") = 1;
            value("cap4") = 1;
            value("cutscene") = 0;
            hideText("objetivo");
            changeScene("cemiterio");
        });
    }

    void onUpdate(float dt) override
    {
        if (!rodando_ && value("duto_fim_eu") && !value("cap3_fim") && !value("cap3_final_eu") && !dialogueOpen() && !gamePaused())
        {
            value("cap3_final_eu") = 1;
            cena();
        }
        tick(dt);
    }
    void onUI(float dt) override { ui(dt); }
};

class Cap3Padre : public CenaMapa
{
    bool  feito = false, pedido_ = false;
    Sprite padre;

    void onStart() override
    {
        self.setSolid(true);
        message("O padre esta no altar. A porta se fechou atras de voces.", 4.f);
    }

    void cena()
    {
        padre = self;
        const Sprite pl = find("player");
        const Vec2 P = pl.position(), A = padre.position();
        Sprite v1 = find("vela_1"), v2 = find("vela_2");
        atores_ = {&padre};
        const Vec2 meio{(P.x + A.x) / 2.f, (P.y + A.y) / 2.f};
        roteiro({
            camera(meio.x, meio.y),
            fala("Padre", "Aren. Mira. A porta estava aberta. Esta sempre."),
            anda(&padre, P.x - 4.f, P.y - 62.f, 16.f),
            fala("Mira", "Nunca dissemos nossos nomes ao senhor."),
            fala("Padre", "Ninguem precisa dizer. Esta vila me confessou por vinte anos. Aprendi a nunca esquecer um nome."),
            fala("Mira", "O Anselmo escreveu isso. Que quem usasse o rosto dele nunca erraria o nome de ninguem. Ele errava sempre."),
            fala("Padre", "O Anselmo sabia muita coisa. Morreu sabendo."),
            fala("Aren", "A Helena esperou vinte anos. O senhor disse a ela que o Eliseu tinha fugido."),
            fala("Padre", "Disse. E ela viveu. Tem gente que so aguenta a verdade em doses pequenas. Fui um bom padre, Aren. O melhor que essa vila ja teve."),
            fala("Aren", "Ela morreu hoje. Com a mao na dele."),
            fala("Padre", "Poucos podem dizer isso. Nao me olhem assim. Eu so fiz esperar valer a pena."),
            anda(&padre, P.x - 4.f, P.y - 40.f, 20.f),
            fala("Padre", "Mas chega de rostos."),
            // ---- a mascara cai
            faz([this, v1, v2]() mutable {
                flashR_ = 1.f; tremor_ = 7.f; som(100.f, 0.3f);
                padre.entity().setTexture("ocultista.png"); padre.setPosition(padre.position().x, padre.position().y - 4.f);
                if (v1) v1.entity().setTexture("vela_apagada.png");
                if (v2) v2.entity().setTexture("vela_apagada.png");
            }),
            anim(&fade_, 0.55f, 1.f),
            fala("???", "Existem tres marcas escondidas na gruta do cemiterio. Quando as tres brilharem, a pedra abre, e o que eu sou cruza de uma vez."),
            fala("???", "Eu nao posso tocar nelas. Mas voces podem. Voces sempre chegam ate o fim."),
            faz([this] { tremor_ = 4.f; som(100.f, 0.25f); }), esperar(1.0f),
            faz([this] { tremor_ = 4.f; som(100.f, 0.25f); }), esperar(1.0f),
            faz([this] { tremor_ = 6.f; som(100.f, 0.2f); }), esperar(1.2f),
            fala("", "O sino tocou sozinho, tres vezes. Quando o eco parou, o padre ja nao estava la."),
            faz([this] { padre.setVisible(false); }),
            falas("Aren: Ele precisa de nos para abrir a gruta.^Mira: E a gente precisa chegar la primeiro.^Aren: A lamparina da Helena se apagou hoje. Eu quero ver a dele apagar tambem.^Mira: Amanhece em poucas horas. Vamos."),
            anim(&fade_, 1.f, 1.5f),
            cartao("CAPITULO 3 CONCLUIDO", "O FIM COMECA", 4.5f),
            cartao("CAPITULO 4", "A GRUTA DO CEMITERIO", 4.5f),
        }, [this] {
            value("cap3_fim") = 1;
            value("cap4") = 1;
            value("cutscene") = 0;
            hideText("objetivo");
            changeScene("cemiterio");
        });
    }

    void onUpdate(float dt) override
    {
        Game::NetMsg m;
        if (netTake(m, "padre_")) pedido_ = true; // guarda: nao perde se o parceiro pedir durante uma fala
        const bool remotoPediu = pedido_;
        if (!feito && !rodando_ && !dialogueOpen())
        {
            const Sprite p = find("player");
            if (p)
            {
                const float dx = self.position().x - p.position().x, dy = self.position().y - p.position().y;
                if (remotoPediu || dx * dx + dy * dy <= 100.f * 100.f)
                {
                    feito = true;
                    if (!remotoPediu) netSend("padre_cena");
                    pedido_ = false;
                    cena();
                }
            }
        }
        if (!rodando_ && !feito) self.setLayer(10 + static_cast<int>(self.position().y) + 20);
        tick(dt);
    }
    void onUI(float dt) override { ui(dt); }
};
} // namespace

EASYRPG_SCRIPT(Cap3Viuva)
EASYRPG_SCRIPT(Cap3Padre)
EASYRPG_SCRIPT(Cap3Final)
