// Tela de inicio: titulo, menu (Novo Jogo / Continuar / Sair), musica com fade e fade para preto.
// Esta na cena "titulo" (scenes/titulo.json), que e a primeira do jogo (Player/main.cpp).
// Musica: coloque assets/titulo.ogg (se nao existir, so aparece um aviso e o resto funciona).
#include <EasyRPG.hpp>

class TelaInicio : public easyrpg::Script
{
    static constexpr const char* kPrimeiraCena = "mansao";
    easyrpg::Menu menu;
    float         tempo = 0.f;   // para o titulo "respirar"
    float         fade = 0.f;    // 0 = sem fade, 1 = preto total
    int           destino = -1;  // 0 = novo jogo, 1 = continuar (esperando o fade acabar)

    void onStart() override
    {
        self.setSolid(false);
        menu.title("").items({"Novo Jogo", "Continuar", "Sair"}).minWidth(180);
        menu.enable(1, hasSave(1));
        menu.show();
        playMusicFadeIn("titulo.ogg", 3.f, true, 80.f); // sobe devagar em 3 s
    }

    void onUI(float dt) override
    {
        tempo += dt;
        const Vec2 t = screenSize();

        // Fundo e titulo (texto grande: escala maior que a automatica)
        drawRect(0, 0, t.x, t.y, {8, 6, 12, 255});
        const float pulso = 0.5f + 0.5f * std::sin(tempo * 1.5f);
        const float esc = canvas().textScale() * 4.f;
        const std::string nome = "AURORA"; // troque pelo nome do seu jogo
        drawText(nome, (t.x - canvas().textWidth(nome, esc)) / 2.f, t.y * 0.18f,
                 {static_cast<std::uint8_t>(180 + 60 * pulso), 60, 60, 255}, esc);
        const std::string sub = "um jogo de terror";
        drawText(sub, (t.x - canvas().textWidth(sub)) / 2.f, t.y * 0.18f + esc * 10.f, {150, 150, 170, 255});

        if (destino < 0)
        {
            switch (menu.run(game()))
            {
            case 0: destino = 0; break;
            case 1: destino = 1; break;
            case 2: case easyrpg::Menu::kCancel: quitGame(); return;
            default: break;
            }
            if (destino >= 0)
            {
                playSound("blip.wav");
                fadeOutMusic(1.f);
            }
        }
        else
        {
            fade = std::min(1.f, fade + dt / 1.f); // 1 s ate escurecer
            drawRect(0, 0, t.x, t.y, {0, 0, 0, static_cast<std::uint8_t>(255 * fade)});
            if (fade >= 1.f)
            {
                if (destino == 1 && hasSave(1))
                    loadGame(1);
                else
                    changeScene(kPrimeiraCena);
                destino = -1; // evita repetir
            }
        }
    }
};

EASYRPG_SCRIPT(TelaInicio)
