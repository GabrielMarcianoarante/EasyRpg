// Camera segue o inimigo. Anexe a QUALQUER entidade da cena (Inspector > Script).
// C alterna entre seguir o inimigo e voltar ao jogador. Troque o nome em kAlvo.
// Tudo aqui e script: a engine nao precisa ser alterada.
#include <EasyRPG.hpp>

class CameraNoInimigo : public easyrpg::Script
{
    static constexpr const char* kAlvo = "inimigo"; // nome da entidade no editor
    bool noInimigo = false;

    void onStart() override { self.setSolid(false); }

    void onUpdate(float) override
    {
        if (!keyPressed(Key::C))
            return;
        if (!noInimigo && !find(kAlvo))
        {
            message(std::string("Nao achei a entidade '") + kAlvo + "' nesta cena.");
            return;
        }
        noInimigo = !noInimigo;
        cameraTarget(noInimigo ? kAlvo : "player", 4.f); // suave: o enquadramento desliza ate o alvo
        cameraZoom(noInimigo ? 3.f : 2.f);              // opcional: aproxima no inimigo
    }
};

EASYRPG_SCRIPT(CameraNoInimigo)
