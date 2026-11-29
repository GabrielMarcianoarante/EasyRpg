// PUBLICO: musica ambiente das cenas do capitulo 2 (caminho e Mansao Braco Direito). Ponha uma entidade "ambiente" com este script.
// Toca ao entrar na cena e volta a tocar se a cena atual mudar de trilha (valor "musica_cena").
#include <EasyRPG.hpp>

namespace
{
class Ambiente : public easyrpg::Script
{
    void onUpdate(float) override
    {
        const int id = game().scene().name() == "vila2" ? 1 : 2;
        if (value("musica_cena") == id) return;
        value("musica_cena") = id;
        playMusicFadeIn(id == 1 ? "caminho_nevoa.ogg" : "mansao_noite.ogg", 3.f, true, id == 1 ? 60.f : 65.f);
    }
};
} // namespace

EASYRPG_SCRIPT(Ambiente)
