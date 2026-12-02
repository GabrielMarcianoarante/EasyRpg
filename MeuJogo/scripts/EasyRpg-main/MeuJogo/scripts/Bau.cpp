// Bau que da um item uma unica vez. Nome da entidade: Bau_<Item>_<numero>, ex.: Bau_Alianca_1, Bau_Moeda_2.
// Colisor habilitado e NAO solido. Aperte E perto dele.
#include <EasyRPG.hpp>

class Bau : public easyrpg::Script
{
    std::string item, chave;
    bool        perto = false;
    static const void*& dono() { static const void* d = nullptr; return d; }

    static std::string icone(const std::string& i)
    {
        if (i == "Alianca")   return "alianca.png";
        if (i == "ChaveNegra") return "chave_negra.png";
        if (i == "Pa")        return "pa.png";
        if (i == "Moeda")     return "moeda.png";
        return "";
    }

    void onStart() override
    {
        dono() = nullptr; hideText("dica");
        const std::string nome = self.entity().name(); // Bau_Item_N
        const auto a = nome.find('_'), b = nome.find('_', a + 1);
        item = nome.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
        chave = "bau_" + game().scene().name() + "_" + nome;
    }

    void onUpdate(float) override
    {
        const Sprite p = find("player");
        bool agora = false;
        if (p && !dialogueOpen() && !gamePaused())
        {
            const Vec2 a = self.position(), q = p.position();
            const float dx = (a.x + 8.f) - (q.x + 8.f), dy = (a.y + 8.f) - (q.y + 10.f);
            agora = dx * dx + dy * dy <= 26.f * 26.f;
        }
        if (agora && !perto && !dono()) { dono() = this; perto = true; }
        if (!agora && perto) { perto = false; if (dono() == this) { dono() = nullptr; hideText("dica"); } }
        if (!perto) return;
        showText("dica", value(chave) ? "[E] Bau vazio" : "[E] Abrir bau", 8.f, 30.f);
        if (!keyPressed(Key::E)) return;
        if (value(chave))
        {
            say("O bau esta vazio.");
            return;
        }
        value(chave) = 1;
        value("stat_baus") += 1;
        value("stat_itens") += 1;
        inventory().add(item, 1, icone(item));
        playSound("blip.wav");
        say("Voce abriu o bau e encontrou: " + item + ".");
        if (item == "Alianca")
        {
            // Historia: a mae do Thomas escondeu a alianca do Eliseu aqui antes de ser levada.
            value("achou_bilhete_mae") = 1;
            say("Narrador", "Embaixo da alianca, um bilhete dobrado, escrito com pressa e com a mao tremendo.");
            say("Narrador", "\"Thomas, se voce estiver lendo isto, nao fale com ninguem e nao saia de casa. Eu vi levarem o Eliseu para a gruta. Fui atras. Vi quem fez, e eles me viram. Guarde esta alianca para a viuva. Mamae te ama.\"");
        }
    }
};

EASYRPG_SCRIPT(Bau)
