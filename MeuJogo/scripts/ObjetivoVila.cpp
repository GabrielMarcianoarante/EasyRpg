// Objetivo na tela enquanto voce explora a vila (capitulo 1). Fica numa entidade vazia da cena.
#include <EasyRPG.hpp>

class ObjetivoVila : public easyrpg::Script
{
    void onStart() override
    {
        if (inventory().has("MedalhaoEsquerdo") && inventory().has("MedalhaoDireito"))
            showText("objetivo", "Objetivo: abra o portao norte da praca", 8.f, 8.f);
        else
            showText("objetivo", "Objetivo: explore a vila e ache os dois medalhoes", 8.f, 8.f);
    }
};

EASYRPG_SCRIPT(ObjetivoVila)
