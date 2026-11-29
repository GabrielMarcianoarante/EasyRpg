// PUBLICO: esconderijo de item. Nome "Esconderijo_<Item>_<n>" (ex.: Esconderijo_ChaveMansao_1). Aperte [E] perto para revirar.
// Ao achar, o item vai para a mochila (uma vez so). Textos por item em dadosDe().
#include <EasyRPG.hpp>
#include "Dupla.hpp"

namespace
{
class Esconderijo : public easyrpg::Script
{
    static const void*& dono() { static const void* d = nullptr; return d; }
    std::string item, id;
    bool        perto = false;

    struct Dados { const char* antes; const char* depois; const char* icone; const char* nome; float dx, dy; };
    static Dados dadosDe(const std::string& i)
    {
        if (i == "ChaveMansao")
            return {"Aren: A agua ainda mora aqui embaixo. Olha o balde, Mi.^Mira: Tem algo preso no fundo dele... uma chave grande, com uma pedra vermelha.^Aren: O jardineiro nunca confiou em ninguem. Eu gosto dele.",
                    "O balde balanca vazio. A agua la embaixo continua escura e muito parada.", "chave_mansao.png", "Chave da Mansao", 20.f, 34.f};
        if (i == "ChaveCozinha")
            return {"Mira: Este livro esta oco. Tem uma chave pequena, de ferro, enrolada num pano.^Aren: Um mordomo que esconde chaves em livros. Gosto dele.",
                    "O espaco vazio onde ficava o livro. So poeira.", "chave_ferrugem.png", "Chave da Cozinha", 8.f, 8.f};
        if (i == "ChaveQuarto")
            return {"Aren: O forno ainda esta morno. Tem uma chave negra no meio das cinzas.^Mira: Nao encosta com a mao nua, Ren.^Aren: Tarde demais. Ai. Mas e uma chave.",
                    "Cinzas e carvao. Nada mais.", "chave_negra.png", "Chave do Quarto", 8.f, 8.f};
        if (i == "ChaveCapela")
            return {"Mira: Debaixo do colchao ha uma chave rugosa, pesada, com uma cruz gravada.^Aren: Quem dorme em cima de uma chave da capela nao dorme bem.",
                    "A cama e velha e o colchao esta vazio.", "chave_rugosa.png", "Chave da Capela", 8.f, 8.f};
        return {"Voce encontra algo.", "Nada mais aqui.", "chave.png", i.c_str(), 8.f, 8.f};
    }

    void onStart() override
    {
        dono() = nullptr; hideText("dica");
        const std::string n = self.entity().name();
        const auto a = n.find('_'), b = n.find_last_of('_');
        item = (a != std::string::npos && b > a) ? n.substr(a + 1, b - a - 1) : n;
        id = "esc_" + item;
    }
    void onUpdate(float) override
    {
        const Sprite p = find("player");
        bool agora = false;
        if (p && !dialogueOpen() && !gamePaused())
        {
            const Vec2 a = self.position(), q = p.position();
            const Dados d0 = dadosDe(item);
            const float dx = (a.x + d0.dx) - (q.x + 8.f), dy = (a.y + d0.dy) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 30.f * 30.f;
        }
        if (agora && !perto && !dono()) { dono() = this; perto = true; }
        if (!agora && perto) { perto = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto) return;
        showText("dica", "[E] Examinar", 8.f, 30.f);
        if (!keyPressed(Key::E)) return;
        const Dados d = dadosDe(item);
        int& feito = value(id);
        if (feito)
        {
            for (const auto& f : dupla::dividir(d.depois)) say(f.quem, f.texto);
            return;
        }
        feito = 1;
        for (const auto& f : dupla::dividir(d.antes)) say(f.quem, f.texto);
        inventory().add(item, 1, d.icone);
        value("stat_itens") += 1;
        say(std::string("Voce encontrou: ") + d.nome + ".");
        playSound("blip.wav", 100.f, 1.4f);
    }
};
} // namespace

EASYRPG_SCRIPT(Esconderijo)
