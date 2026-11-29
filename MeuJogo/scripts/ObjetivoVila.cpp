// Objetivo na tela enquanto voce explora a vila (capitulo 1). Fica numa entidade vazia da cena.
#include <EasyRPG.hpp>

class ObjetivoVila : public easyrpg::Script
{
    void onUpdate(float) override
    {
        const int m = (inventory().has("MedalhaoEsquerdo") ? 1 : 0) + (inventory().has("MedalhaoDireito") ? 1 : 0);
        const bool grade = value("p_grade") != 0;
        if (value("portao_aberto"))
            showText("objetivo", "Objetivo: siga pelo portao norte", 8.f, 8.f);
        else if (m == 2 && grade)
            showText("objetivo", "Objetivo: abra o portao norte da praca", 8.f, 8.f);
        else
            showText("objetivo", "Objetivo: medalhoes " + std::to_string(m) + "/2 e grade do portao " + (grade ? "aberta" : "fechada") +
                                     ". (Cavaleiro: dicas)", 8.f, 8.f);
    }
};

EASYRPG_SCRIPT(ObjetivoVila)
