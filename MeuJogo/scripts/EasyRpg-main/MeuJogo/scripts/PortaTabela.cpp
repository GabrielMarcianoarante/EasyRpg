// Portas das casas novas do capitulo 1. O NOME da entidade escolhe o destino (tabela abaixo).
// Colisor habilitado e NAO solido. "item" vazio = sempre abre.
#include <EasyRPG.hpp>

class PortaTabela : public easyrpg::Script
{
    struct Rota { const char* nome; const char* cena; const char* entrada; const char* item; const char* trancada; };
    float espera = 0.f;

    static const std::vector<Rota>& rotas()
    {
        static const std::vector<Rota> r = {
            {"porta_esq3",  "casa_esq_3",    "entrada_casa", "",          ""},
            {"porta_dir3",  "casa_dir_3",    "entrada_casa", "ChaveNegra", "Trancada com uma chave negra, pesada e fria."},
            {"porta_praca1", "casa_praca_1", "entrada_casa", "",          ""},
            {"porta_praca2", "casa_praca_2", "entrada_casa", "Talisma",   "Ha uma marca estranha na porta. Parece reagir a algo."},
            {"sair_esq3",   "vila_esquerda", "entrada_casa3", "",         ""},
            {"sair_dir3",   "vila_direita",  "entrada_casa3", "",         ""},
            {"sair_praca1", "vila_praca",    "entrada_casa_a", "",        ""},
            {"sair_praca2", "vila_praca",    "entrada_casa_b", "",        ""},
        };
        return r;
    }

    void onUpdate(float dt) override { if (espera > 0.f) espera -= dt; }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen())
            return;
        for (const Rota& r : rotas())
        {
            if (self.entity().name() != r.nome)
                continue;
            const std::string item = r.item;
            const std::string passou = "porta_" + game().scene().name() + "_" + r.nome;
            if (item.empty() || value(passou) || inventory().has(item))
            {
                if (!item.empty() && !value(passou))
                {
                    value(passou) = 1; // item gasto na primeira vez; depois a porta fica destrancada
                    inventory().remove(item);
                }
                changeScene(r.cena, r.entrada);
            }
            else if (espera <= 0.f)
            {
                message(r.trancada, 3.f);
                espera = 2.5f;
            }
            return;
        }
    }
};

EASYRPG_SCRIPT(PortaTabela)
