// NPC do capitulo 1. O nome da entidade escolhe quem fala (Cavaleiro, Corvo, Viuva, Coveiro, Bruxa,
// Estranho, Menino, Fantasma, Esqueleto, Eremita). Encoste para conversar. Sem acentos (a fonte nao tem).
// Conta nas estatisticas (Tab) so na primeira conversa com cada NPC.
#include <EasyRPG.hpp>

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
        self.setSolid(true);
        quem = self.entity().name();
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
        espera = 1.5f;
        int& visitas = value("npc_" + quem);
        const bool primeira = (visitas == 0);
        if (primeira) value("stat_npcs") += 1;
        ++visitas;
        falar(primeira, visitas);
    }

    void d(const std::string& t) { say(quem, t); }
    void dar(const std::string& tira, int nTira, const std::string& da, int nDa, const std::string& msg)
    {
        premio = {tira, nTira, da, nDa, msg};
        temPremio = true;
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
            if (feito) d("Obrigada de novo. Fique longe da cripta, filho.");
            else if (inventory().has("Alianca"))
            {
                d("Minha alianca! Voce a encontrou!");
                d("Ele sempre disse que ela nos protegeria. Tome estas moedas, e tudo o que tenho.");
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
            else d("Ainda aqui? Va. Junte os papeis.");
        }
        else if (quem == "Menino")
        {
            if (primeira)
            {
                d("Shh! Minha mae disse para nao sair de casa.");
                d("Tem luzes no cemiterio toda noite. Mamae diz que e a lua.");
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
