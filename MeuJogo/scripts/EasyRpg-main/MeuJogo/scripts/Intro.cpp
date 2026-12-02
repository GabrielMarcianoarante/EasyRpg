// Introducao da fase: fala inicial e objetivo fixo na tela. Coloque numa entidade vazia da cena.
#include <EasyRPG.hpp>

class Intro : public easyrpg::Script
{
    void onStart() override
    {
        if (inventory().has("Bencao"))
            return; // ja cumpriu o objetivo
        say("Narrador", "A igreja esta silenciosa. Dizem que o padre guarda uma bencao para quem chega aqui.");
        say("Narrador", "Atravesse a nave e fale com o padre, la na frente, perto do altar.");
        showText("objetivo", "Objetivo: fale com o padre", 8.f, 8.f);
    }
};

EASYRPG_SCRIPT(Intro)
