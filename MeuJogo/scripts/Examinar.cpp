// Objetos para examinar: chegue perto e aperte E. O nome da entidade escolhe o texto
// (sem acentos: a fonte nao tem). "lapide_3" usa o 3o texto de "lapide" (volta ao comeco se faltar).
// Conta nas estatisticas (Tab) uma vez por objeto. Entidade sem colisor serve.
#include <EasyRPG.hpp>

class Examinar : public easyrpg::Script
{
    std::string chave, id;
    int         n = 1;
    bool        perto = false;
    static const void*& dono() { static const void* d = nullptr; return d; }

    static std::vector<std::string> textosDe(const std::string& c)
    {
        // ----- lado de fora -----
        if (c == "lapide") return {
            "Uma lapide sem nome. A chuva apagou as letras ha muito tempo.",
            "\"Aqui jaz quem confiou demais.\" O resto esta riscado.",
            "A terra diante da lapide esta fofa. Alguem cavou aqui recentemente.",
            "Duas datas, com so um dia de diferenca. Uma crianca.",
            "A lapide esta rachada ao meio, como se algo tivesse tentado sair."};
        if (c == "cruz") return {
            "Uma cruz de pedra coberta de musgo.",
            "Na base da cruz ha velas derretidas. Alguem reza aqui.",
            "A cruz esta inclinada para o norte, para o portao do cemiterio."};
        if (c == "tumba_azul") return {
            "Flores azuis frescas. Alguem ainda visita estes tumulos.",
            "Os tumulos azuis estao quentes ao toque. Estranho."};
        if (c == "banco") return {
            "Um banco de madeira. Nele alguem gravou: \"Esperei por voce.\"",
            "Um banco frio. O musgo diz que ninguem senta aqui ha anos.",
            "Embaixo do banco ha migalhas de pao e penas pretas."};
        if (c == "lampiao") return {
            "Um lampiao ainda aceso. Ninguem lembra quem o acende.",
            "A chama do lampiao nao balanca, mesmo com o vento.",
            "O lampiao zumbe baixinho, como se sussurrasse."};
        if (c == "moita") return {
            "Uma moita espinhosa. Algo se mexeu... era so o vento.",
            "Entre os espinhos ha um pedaco de tecido preto.",
            "A moita cheira a ervas amargas."};
        // ----- dentro das casas -----
        if (c == "teia") return {"Teias de aranha tao antigas que viraram cortina.", "A teia treme. Nao ha aranha a vista."};
        if (c == "ossos") return {"Ossos de algum animal. Espero que seja um animal.", "Costelas presas na parede, como um enfeite macabro."};
        if (c == "estante") return {
            "Frascos de ervas e liquidos coloridos. Nada que eu reconheca.",
            "Um frasco com a etiqueta \"nao beba\". Escrita tres vezes.",
            "Livros de receitas. Metade dos ingredientes e \"paciencia\"."};
        if (c == "mesa") return {
            "Uma mesa manchada de escuro. Prefiro nao saber do que.",
            "Uma mesa pequena. Sobre ela, so poeira e um circulo de cera."};
        if (c == "cadeira") return {"Uma cadeira de madeira. Range sozinha as vezes.", "Uma cadeira quebrada, com marcas de garra."};
        if (c == "lampada") return {"Uma luz azul e fria, sem chama nem oleo.", "A luz azul pulsa no ritmo da minha respiracao."};
        if (c == "sombra") return {"Uma silhueta palida no canto. Quando olho, ela some."};
        if (c == "cranio") return {"Um cranio antigo. Falta um dente de ouro.", "Ossos e um cranio arrumados com cuidado. Quase carinho."};
        if (c == "mancha") return {"Uma mancha vermelha no chao. Ja secou.", "A mancha forma uma mao espalmada na parede."};
        if (c == "simbolo") return {"Um simbolo vermelho riscado na parede. Sinto que ele me observa.", "Um pentagrama. Alguem tentou apagar, sem sucesso."};
        if (c == "lareira") return {"A lareira esta fria ha anos. Ha cinzas, e uma colher dentro.", "Dentro da lareira, um brinquedo de madeira queimado pela metade."};
        if (c == "relogio") return {"O relogio parou as tres e sete. Sempre as tres e sete.", "O pendulo do relogio balanca, mas os ponteiros nao andam."};
        if (c == "retrato") return {
            "Um retrato de olhos vermelhos. Eles seguem meus passos.",
            "Uma mulher de vestido roxo sorri no quadro. O sorriso parece novo demais.",
            "Uma moldura vazia. A tinta da parede e mais clara onde a pintura ficava."};
        if (c == "janela") return {"A lua entra pela janela. La fora, a vila dorme.", "Pela janela vejo o portao do cemiterio. Uma luz fraca brilha la."};
        if (c == "grade") return {"Uma janela gradeada. Do outro lado, so escuridao.", "As grades foram arranhadas por dentro."};
        if (c == "arvore") return {"Uma arvore seca. Um corvo me observa dos galhos.", "A arvore tem marcas de corda no galho mais forte."};
        return {"..."};
    }

    void onStart() override
    {
        dono() = nullptr; hideText("dica");
        std::string nome = self.entity().name();
        const auto t = nome.find_last_of('_');
        chave = nome;
        if (t != std::string::npos && nome.find_first_not_of("0123456789", t + 1) == std::string::npos && t + 1 < nome.size())
        {
            chave = nome.substr(0, t);
            n = std::atoi(nome.c_str() + t + 1);
        }
        id = "ex_" + game().scene().name() + "_" + nome;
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
        if (!perto)
            return;
        showText("dica", "[E] Examinar", 8.f, 30.f);
        if (!keyPressed(Key::E))
            return;
        const auto textos = textosDe(chave);
        say(textos[static_cast<size_t>(std::max(1, n) - 1) % textos.size()]);
        int& visto = value(id);
        if (!visto) { visto = 1; value("stat_exame") += 1; }
    }
};

EASYRPG_SCRIPT(Examinar)
