// PRIVADO (so a cena "vila2"): comeco do capitulo 2. A estrada de terra que sai da propriedade do padre
// e segue ate a mansao do braco direito. Fala inicial e objetivo.
#include <EasyRPG.hpp>
#include "../Dupla.hpp"

namespace
{
class IntroVila2 : public easyrpg::Script
{
    void onStart() override
    {
        if (!value("cap2_visto"))
        {
            value("cap2_visto") = 1;
            say("Narrador", "Atras deles, os portoes da propriedade do padre rangem e ficam em silencio. A estrada de terra segue para o norte, engolida pela nevoa.");
            say(dupla::kJ1, "Mi... o ajudante que nos entregou as armas. Ele sorria o tempo todo.");
            say(dupla::kJ2, "Porque sabia. O padre chamou de \"braco direito\". Ele mora no fim desta estrada.");
            say(dupla::kJ1, "Entao e la que a gente vai. Eu vou na frente.");
            say(dupla::kJ2, "Vai, Ren. Eu fico perto o bastante para voce nao notar.");
        }
        showText("objetivo", "Objetivo: siga a estrada ate a mansao", 8.f, 8.f);
    }
};
} // namespace

EASYRPG_SCRIPT(IntroVila2)
