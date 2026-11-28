// Objetivo da fase: encoste no padre. Ele conversa e entrega a "Bencao" (que destrava a porta da igreja).
#include <EasyRPG.hpp>

class Padre : public easyrpg::Script
{
    bool  conversou = false;
    float espera = 0.f;

    void onStart() override { self.setSolid(true); }

    void onUpdate(float dt) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20); // OrdemY: quem esta mais abaixo desenha na frente
        if (espera > 0.f)
            espera -= dt;
        // depois que a conversa termina, libera a saida
        if (conversou && !dialogueOpen() && !inventory().has("Bencao"))
        {
            inventory().add("Bencao", 1);
            hideText("objetivo");
            playSound("blip.wav");
            message("Objetivo concluido! Pegue seu equipamento la fora.", 4.f);
        }
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || espera > 0.f)
            return;
        espera = 1.5f;
        if (!value("npc_Padre")) { value("npc_Padre") = 1; value("stat_npcs") += 1; }
        if (inventory().has("Bencao"))
        {
            say("Padre", "Va em paz. Estarei rezando por voces. Sempre.");
            return;
        }
        if (conversou)
            return;
        conversou = true;
        say("Padre", "Ah, voces vieram. Que alegria saber que ainda existem pessoas dispostas a ajudar esta vila.");
        say("Padre", "Os tempos sao dificeis, mas gente corajosa como voces me da esperanca.");
        say("Padre", "Vou informar ao rei sobre a coragem de voces. Ele saberia recompensar.");
        say("Padre", "Pegue seus equipamentos do lado de fora da igreja. La a missao comeca. Va com a minha bencao.");
    }
};

EASYRPG_SCRIPT(Padre)
