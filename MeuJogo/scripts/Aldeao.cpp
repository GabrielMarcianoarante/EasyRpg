// NPC do capitulo 1. O nome da entidade escolhe quem fala (Cavaleiro, Corvo, Viuva, Coveiro, Bruxa,
// Estranho, Menino, Fantasma, Esqueleto, Eremita). Encoste para conversar. Sem acentos (a fonte nao tem).
// Conta nas estatisticas (Tab) so na primeira conversa com cada NPC.
#include <EasyRPG.hpp>
#include "Dupla.hpp"

class Aldeao : public easyrpg::Script
{
    struct Premio { std::string tira; int nTira = 0; std::string da; int nDa = 0; std::string msg; };
    float  espera = 0.f;
    bool   temPremio = false;
    Premio premio;
    std::string quem;
    bool perguntar = false, esperando = false;

    static std::string icone(const std::string& item)
    {
        if (item == "Moeda")  return "moeda.png";
        if (item == "Talisma") return "talisma.png";
        if (item == "Cajado")  return "cajado.png";
        if (item == "Espada")  return "espada.png";
        if (item == "Arco")    return "arco.png";
        return "";
    }

    void onStart() override
    {
        quem = self.entity().name();
        self.setSolid(true);
        if (quem == "ViuvaMina" && (!value("viuva_mina") || value("cap3_viuva"))) { self.setVisible(false); self.setSolid(false); }
        const auto t = quem.find_last_of('_');
        if (t != std::string::npos) quem.erase(t);
    }

    void onUpdate(float dt) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20); // OrdemY
        if (espera > 0.f) espera -= dt;
        if (perguntar && !dialogueOpen())
        {
            perguntar = false;
            esperando = true;
            ask("Qual sera o seu papel na missao?", {"Mago", "Guerreiro", "Arqueiro"});
        }
        if (esperando)
        {
            const int a = takeAnswer();
            if (a >= 0)
            {
                esperando = false;
                static const char* itens[] = {"Cajado", "Espada", "Arco"};
                static const char* nomes[] = {"Mago", "Guerreiro", "Arqueiro"};
                value("classe") = a + 1;
                inventory().add(itens[a], 1, icone(itens[a]));
                value("stat_itens") += 1;
                playSound("blip.wav");
                d(std::string("Otima escolha, ") + nomes[a] + ". Aqui esta o seu equipamento: " + itens[a] + ".");
                d("O tempo esta acabando. Logo tudo estara terminado, de um jeito ou de outro.");
                d("Separem-se. Assim cobrem mais terreno: um pela esquerda, outro pela direita.");
                // Despedida da dupla (vale para qualquer classe escolhida)
                say(dupla::kJ2, "Nao gosto de nos separar.");
                say(dupla::kJ1, "Nem eu. Mas a vila e pequena. Se gritar, eu ouco.");
                say(dupla::kJ2, "Entao nao faca besteira enquanto eu nao estiver olhando.");
                say(dupla::kJ1, "Prometo. ...Se cuida, Mi.");
                say(dupla::kJ2, "Voce tambem, Ren.");
            }
        }
        if (temPremio && !dialogueOpen())
        {
            temPremio = false;
            if (!premio.tira.empty()) inventory().remove(premio.tira, premio.nTira);
            if (!premio.da.empty())
            {
                inventory().add(premio.da, premio.nDa, icone(premio.da));
                value("stat_itens") += premio.nDa;
            }
            playSound("blip.wav");
            message(premio.msg, 4.f);
        }
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f)
            return;
        if (quem == "ViuvaMina" && (!value("viuva_mina") || value("cap3_viuva")))
            return;
        espera = 1.5f;
        int& visitas = value("npc_" + quem);
        const bool primeira = (visitas == 0);
        if (primeira) value("stat_npcs") += 1;
        ++visitas;
        falar(primeira, visitas);
    }

    void d(const std::string& t) { say(quem == "Menino" ? "Thomas" : (quem == "ViuvaMina" ? "Viuva" : quem), t); }
    void dar(const std::string& tira, int nTira, const std::string& da, int nDa, const std::string& msg)
    {
        premio = {tira, nTira, da, nDa, msg};
        temPremio = true;
    }

    std::string dica()
    {
        auto& inv = inventory();
        if (value("portao_aberto")) return "O portao esta aberto. Que a luz o guie.";
        if (!inv.has("MedalhaoDireito"))
        {
            if (value("porta_vila_direita_porta_casa1")) return "O medalhao esta na casa leste do fundo, a que voce abriu com a chave ferrugem.";
            if (inv.has("ChaveFerrugem")) return "A chave ferrugem abre a casa leste do fundo da vila direita.";
            if (value("p_relogios")) return "Algo se soltou na casa leste mais proxima. Examine o quadro de la.";
            if (value("pista_hora")) return "Tres relogios parados: casa oeste, casa da praca e casa leste. Todos em 3:07 (use E perto deles).";
            return "Na vila leste, a casa sem tranca guarda um quadro estranho. Procure um bilhete la.";
        }
        if (!inv.has("MedalhaoEsquerdo"))
        {
            if (value("porta_vila_esquerda_porta_casa2")) return "O cofre da casa oeste do meio guarda o medalhao. A senha esta num bilhete da casa da vela.";
            if (inv.has("Vela") && inv.has("Fosforos")) return "Vela e fosforos juntos: aperte C para acende-la.";
            if (inv.has("VelaAcesa")) return "A casa oeste do meio tem um cofre. A senha esta em um bilhete da casa oeste do fundo.";
            if (inv.has("Vela")) return "A vela esta apagada. Procure fosforos na casa oeste sem tranca.";
            return "Na vila oeste, uma chave rugosa esta jogada ao ar livre. Ela abre uma casa com uma vela.";
        }
        if (!value("p_grade"))
        {
            if (value("pista_tumbas")) return "Pise nas lajes azuis da praca na ordem do bilhete. Errou, recomece.";
            return "A grade do portao se move pelas lajes azuis da praca. O ritual esta num bilhete: a chave negra abre a casa leste do fundo.";
        }
        return "Voce ja tem tudo. O portao esta esperando.";
    }

    void falar(bool primeira, int visitas)
    {
        int& feito = value("q_" + quem);

        if (quem == "Cavaleiro")
        {
            const bool e = inventory().has("MedalhaoEsquerdo"), di = inventory().has("MedalhaoDireito");
            if (primeira)
            {
                d("Alto, viajante. Eu guardo o portao norte desde antes de voce nascer.");
                d("Dizem que o cemiterio guarda aquilo que a vila quer esquecer.");
                d("O portao so abre com dois medalhoes: um azul e um vermelho. Um em cada ponta da vila.");
            }
            else if (!(e && di && value("p_grade"))) d(dica());
            else if (e && di) d("Voce tem os dois medalhoes. O portao esta esperando. Que a luz o guie.");
            else if (e || di) d("Um medalhao ja esta com voce. Falta o da outra ponta da vila.");
            else d("Os medalhoes foram trancados em casas, uma a oeste e outra a leste. Procure as chaves.");
        }
        else if (quem == "Ajudante")
        {
            if (value("classe") == 0)
            {
                d("Ah, finalmente! O padre falou de voces. Estava esperando com o equipamento.");
                d("Mas primeiro preciso saber: que tipo de aventureiro voce e?");
                perguntar = true;
            }
            else d("Esquerda ou direita, tanto faz. Mas nao demorem. Nao ha muito tempo.");
        }
        else if (quem == "Corvo")
        {
            if (primeira)
            {
                d("Crooo! Voce nao devia estar aqui.");
                d("Crooo! Sino calado, vila calada.");
            }
            else if (visitas % 2 == 0) d("Crooo... as velas se apagam uma a uma.");
            else d("Crooo! Doze papeis. Doze pedacos da mesma historia.");
        }
        else if (quem == "Viuva")
        {
            if (feito) d(value("viuva_mina") ? "Nos nos vemos na mina. Va com cuidado, filho." : "Obrigada de novo. Fique longe da cripta, filho.");
            else if (inventory().has("Alianca"))
            {
                d("Minha alianca! Voce a encontrou!");
                if (value("achou_bilhete_mae"))
                {
                    d("Onde voce achou isto?");
                    say(dupla::kJ1, "No bau do menino Thomas. Estava junto com um bilhete da mae dele.");
                    d("...A mae dele. Entao ela tambem viu. Ela viu o que fizeram com o meu Eliseu.");
                    d("Eu nao posso mais ficar parada. Vou descer a mina, onde tudo comecou. Nao diga nada ao menino.");
                    value("viuva_mina") = 1;
                }
                else d("Ele sempre disse que ela nos protegeria.");
                d("Tome estas moedas, e tudo o que tenho.");
                feito = 1;
                dar("Alianca", 1, "Moeda", 2, "Recebeu 2 moedas. A viuva sorri pela primeira vez.");
            }
            else if (primeira)
            {
                d("Perdi minha alianca na noite em que levaram meu marido para a cripta.");
                d("Acho que a deixei na casa de telhado escuro, no canto oeste da vila.");
                d("Se voce a achar, eu lhe sou grata.");
            }
            else d("Casa de telhado escuro, a oeste. Por favor.");
        }
        else if (quem == "ViuvaMina")
        {
            if (value("cap3") && inventory().has("CartaEliseu") && value("cap3_luta"))
            {
                d("Essa letra... o \"e\" dele sempre parecia um \"c\" ao contrario. Meu Deus. E a letra dele.");
                inventory().remove("CartaEliseu");
                value("cap3_viuva_gatilho") = 1; // a cutscene (Cap3Viuva) comeca quando a fala acabar
            }
            else if (value("cap3") && inventory().has("CartaEliseu"))
                d("O que e isso na sua mao? ...Primeiro cuide do que vem atras de voce, filho.");
            else if (value("cap3"))
                d("Deixo a lamparina na janela toda noite. O Eliseu sempre achou o caminho de casa com luz. Se achar qualquer coisa dele, traga.");
            else if (value("resto_total"))
            {
                d("Voce achou ela, nao foi? ...Nao me diga onde. Eu ja sei pelo seu rosto.");
                d("Nao conte ao Thomas. Ele e so uma crianca. Eu mesma cuido de dar a noticia, quando for a hora.");
            }
            else if (primeira)
            {
                d("Eu precisava ver com meus olhos. O Eliseu desceu aqui e nunca voltou.");
                d("A mae do Thomas tambem veio. Nao a vi mais. Se achar algo dela pela estrada, nao deixe o menino saber.");
            }
            else d("Procure pela estrada. Se algo aconteceu com ela, foi por la.");
        }
        else if (quem == "Coveiro")
        {
            if (feito) d("Minha velha companheira de trabalho! Cave fundo, nunca olhe para tras.");
            else if (inventory().has("Pa"))
            {
                d("Minha pa! Pelos santos, achei que nunca mais a veria.");
                d("Tome. E um conselho: nao durma perto dos tumulos azuis.");
                feito = 1;
                dar("Pa", 1, "Moeda", 2, "Recebeu 2 moedas.");
            }
            else if (primeira)
            {
                d("Cavo covas ha trinta anos e nunca vi tantas pedras sem nome.");
                d("Enterrei o padre velho no inverno. O caixao pesava como uma pena. E o padre novo ja estava na igreja antes da terra assentar.");
                d("Perdi minha pa. Sem ela nao trabalho. Deve estar na casa trancada, la no lado leste.");
                d("A chave negra esta na minha casa, aqui na praca. Procure o bau.");
            }
            else d("A pa, filho. A casa trancada, no lado leste.");
        }
        else if (quem == "Bruxa")
        {
            const int n = inventory().count("Erva");
            if (feito) d("Hehe... o talisma abre a porta do eremita, aqui na praca, lado leste.");
            else if (n >= 3)
            {
                d("Tres ervas de lua! Hehe, o nariz nunca erra.");
                d("Tome este talisma. Ele abre portas que o medo fechou.");
                feito = 1;
                dar("Erva", 3, "Talisma", 1, "Recebeu: Talisma. A casa do eremita, na praca, vai abrir.");
            }
            else if (primeira)
            {
                d("Hehe... voce cheira a estrada e a medo.");
                d("Preciso de tres ervas de lua para meu preparo. Estao espalhadas: praca, oeste e leste.");
                d("Traga-as e eu lhe dou um talisma.");
            }
            else d("Ervas de lua: " + std::to_string(n) + "/3. Procure melhor, hehe.");
        }
        else if (quem == "Estranho")
        {
            if (primeira)
            {
                d("...Voce me achou. Poucos acham.");
                d("Nesta vila nada e o que parece. Nem o silencio, nem o sino.");
                d("Junte os papeis. Eles dizem mais do que as bocas.");
            }
            else if (visitas >= 3) d("Eles me trouxeram sem saber o que traziam. Quem esta de partida me ve primeiro.");
            else d("Ainda aqui? Va. Junte os papeis.");
        }
        else if (quem == "Menino")
        {
            if (primeira)
            {
                d("Shh! Minha mae disse para nao sair de casa.");
                d("Tem luzes no cemiterio toda noite. Mamae diz que e a lua.");
            }
            else if (visitas == 2)
            {
                d("Mamae foi ver o tumulo do papai e disse que voltava antes do amanhecer. Ja faz tres dias.");
                d("Ela estava com o lenco azul que o papai deu. Voce viu ela? Ela nunca sai sem o lenco.");
            }
            else d("Ontem alguem chamou meu nome la fora. Era a voz do meu pai. Ele morreu ano passado.");
        }
        else if (quem == "Fantasma")
        {
            if (primeira)
            {
                d("Eu... moro aqui desde antes da igreja existir.");
                d("Nao tenha medo. Os vivos sao bem mais perigosos que eu.");
            }
            else d("Ainda nao e hora. Ainda nao e hora. Procure o papel que deixei.");
        }
        else if (quem == "Esqueleto")
        {
            if (primeira)
            {
                d("Nao se assuste! Sou so o ajudante do coveiro.");
                d("Ele me paga em biscoitos. Eu nao tenho estomago, mas e a intencao que conta.");
            }
            else d("Quer um biscoito? Ah, voce nao tem... eu tambem nao.");
        }
        else if (quem == "Eremita")
        {
            if (primeira)
            {
                d("Ja fui devoto, ha muito tempo. Hoje prefiro minha porta trancada.");
                d("Se ouvir o sino tocar, nao va ve-lo.");
            }
            else d("Os medalhoes nao abrem o portao. Eles o fecham. Lembre-se disso.");
        }
        else d("...");
    }
};

EASYRPG_SCRIPT(Aldeao)
