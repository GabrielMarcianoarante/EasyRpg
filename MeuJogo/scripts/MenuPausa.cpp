// Pausa em forma de DIARIO. Tab abre o "Caderno da Mira" (um livro aberto, duas paginas). Esc ou Tab fecha.
// Fica numa entidade "menu_pausa" em cada cena. Teclado: setas / A D viram a pagina, W S + Enter escolhem no indice.
// Mouse: botoes Voltar / Avancar nas paginas e clique no indice.
//
// Secoes (todas montadas a partir do que o jogador ja viveu, via value(...) e inventory()):
//   Caderno da Mira    entradas que aparecem conforme o progresso (com fotinhas)
//   Quem encontramos   polaroids dos moradores, com uma notinha da Mira ao lado
//   Pistas / Papeis    textos achados (rolam sozinhos para as proximas paginas)
//   Mochila            itens com seus icones
//   Estatisticas       os numeros do capitulo
// Para uma entrada nova no caderno: acrescente uma linha em montar(), na lista "entradas".
// Para uma pessoa nova: uma linha em pessoas(). Fotos usam PNGs de assets/ (retrato_*.png). Sem acentos (a fonte nao tem).
#include <EasyRPG.hpp>
#include "Pistas.hpp"
#include "Controles.hpp"
#include <cmath>

namespace cor
{
using easyrpg::UiColor;
constexpr UiColor fundo{0, 0, 0, 175}, sombra{0, 0, 0, 110}, couro{98, 56, 36, 255}, couroEscuro{44, 24, 16, 255};
constexpr UiColor papelE{234, 219, 183, 255}, papelD{229, 213, 175, 255}, folha{222, 205, 166, 255};
constexpr UiColor borda{204, 187, 146, 255}, pauta{211, 194, 155, 255}, lombada{70, 44, 24, 255};
constexpr UiColor tinta{58, 40, 30, 255}, nota{34, 54, 104, 255}, titulo{128, 36, 36, 255}, sub{140, 78, 40, 255};
constexpr UiColor leve{150, 130, 105, 255}, verde{36, 104, 60, 255}, fita{238, 224, 130, 190}, fitaBorda{200, 180, 90, 130};
constexpr UiColor moldura{250, 246, 236, 255}, molduraBorda{176, 164, 136, 255}, foto{36, 32, 44, 255}, fotoVazia{84, 76, 68, 255};
constexpr UiColor botao{120, 76, 50, 255}, botaoSobre{156, 100, 64, 255}, botaoOff{170, 150, 120, 150}, marcador{150, 32, 44, 255};
constexpr UiColor destaque{214, 186, 132, 255};
} // namespace cor

class MenuPausa : public ControlesBase
{
    // Totais do capitulo 1 (atualize ao adicionar coisas novas).
    static constexpr int   kNpcs = 13, kPapeis = 23, kExame = 177, kBaus = 4;
    static constexpr float kVirar = 0.30f; // duracao da virada de pagina (s)

    using Cor = easyrpg::UiColor;

    struct Medidas
    {
        float s = 1, lh = 10, bx = 0, by = 0, bw = 0, bh = 0, px = 0, py = 0, pw = 0, ph = 0;
        float fora = 0, dentro = 0, textoW = 0, topo = 0, ps = 48, pad = 4, fw = 0, fh = 0;
        int   linhas = 10, fotoLinhas = 1;
    };
    struct Ret { float x, y, w, h; };
    struct Item
    {
        enum class T { Titulo, Sub, Linha, Nota, Leve, Foto, Stat } t = T::Linha;
        std::string              a, b; // Linha/Nota/Leve/Sub/Titulo: texto. Foto: imagem, legenda. Stat: rotulo, valor
        std::vector<std::string> notas; // Foto: texto ao lado
        bool                     vazio = false, mini = false;
        int                      linhas = 1, linha = 0;
    };
    struct Pagina { int tipo = 0; std::vector<Item> itens; }; // tipo 0 = folha comum, 1 = capa, 2 = indice
    struct Secao { std::string nome; int pagina; };

    bool                aberto = false;
    int                 painel = 0; // 0 livro, 4 controles
    int                 sp = 0, animDe = 0, dirVirar = 1, cursor = 0, linhaAtual = 0;
    float               virar = 0.f; // 0 = parado; senao segundos desde o comeco da virada
    Vec2                ultimoMouse{-1.f, -1.f}, tamMontado{0.f, 0.f};
    Medidas             med;
    std::vector<Pagina> paginas;
    std::vector<Secao>  secoes;

    // ---------- numeros do jogo ----------
    int papeisLidos()
    {
        int t = 0;
        for (int i = 1; i <= kPapeis; ++i) t += value("papel_" + std::to_string(i)) ? 1 : 0;
        return t;
    }

    int lugares()
    {
        static const char* cenas[] = {"mansao", "vila_praca", "vila_esquerda", "vila_direita", "casa_esq_1", "casa_esq_2",
                                      "casa_dir_1", "casa_dir_2", "casa_esq_3", "casa_dir_3", "casa_praca_1", "casa_praca_2"};
        int n = 0;
        for (const char* c : cenas) n += value(std::string("lugar_") + c) ? 1 : 0;
        return n;
    }

    static std::string frac(int a, int b) { return std::to_string(a) + " / " + std::to_string(b); }

    // ---------- medidas e texto ----------
    Medidas medidas()
    {
        const Vec2 t = screenSize();
        Medidas    m;
        m.s = canvas().textScale();
        m.lh = 10.f * m.s;
        const float b = 5.f * m.s; // espessura da capa de couro
        m.bh = std::floor(t.y * 0.9f);
        m.pw = std::floor(std::min(t.x * 0.94f, m.bh * 1.55f) / 2.f - b);
        m.bw = m.pw * 2.f + b * 2.f;
        m.bx = std::floor((t.x - m.bw) / 2.f);
        m.by = std::floor((t.y - m.bh) / 2.f);
        m.px = m.bx + b;
        m.py = m.by + b;
        m.ph = m.bh - b * 2.f;
        m.fora = 11.f * m.s;
        m.dentro = 15.f * m.s;
        m.textoW = m.pw - m.fora - m.dentro;
        m.topo = m.py + 11.f * m.s;
        m.linhas = std::max(8, static_cast<int>(std::floor((m.ph - 28.f * m.s) / m.lh)));
        m.ps = 16.f * (m.s >= 2.f ? 5.f : 3.f); // a foto e um PNG 16x16 ampliado
        m.pad = 5.f * m.s;
        m.fw = m.ps + m.pad * 2.f;
        m.fh = m.pad + m.ps + 2.f * m.s + 8.f * m.s + m.pad;
        m.fotoLinhas = static_cast<int>(std::ceil(m.fh / m.lh));
        return m;
    }

    std::vector<std::string> quebrar(const std::string& t, float larg, float esc)
    {
        std::vector<std::string> linhas;
        std::string              linha, palavra;
        auto soltar = [&] {
            if (palavra.empty()) return;
            const std::string teste = linha.empty() ? palavra : linha + " " + palavra;
            if (canvas().textWidth(teste, esc) > larg && !linha.empty()) { linhas.push_back(linha); linha = palavra; }
            else linha = teste;
            palavra.clear();
        };
        for (const char c : t) { if (c == ' ') soltar(); else palavra += c; }
        soltar();
        if (!linha.empty()) linhas.push_back(linha);
        return linhas;
    }

    // ---------- montagem das paginas ----------
    void nova(int tipo = 0) { paginas.push_back({}); paginas.back().tipo = tipo; linhaAtual = 0; }

    void colocar(Item it)
    {
        if (paginas.empty() || linhaAtual + it.linhas > med.linhas) nova();
        it.linha = linhaAtual;
        linhaAtual += it.linhas;
        paginas.back().itens.push_back(std::move(it));
    }

    void linha(Item::T t, const std::string& s)
    {
        Item it;
        it.t = t;
        it.a = s;
        colocar(std::move(it));
    }
    void paragrafo(Item::T t, const std::string& s)
    {
        for (const std::string& l : quebrar(s, med.textoW, med.s)) linha(t, l);
    }
    void espaco() { if (linhaAtual > 0 && linhaAtual < med.linhas) linha(Item::T::Linha, ""); }
    void garantir(int n) { if (linhaAtual + n > med.linhas) nova(); } // evita titulo sozinho no fim da pagina

    void titulo(const std::string& s)
    {
        Item it;
        it.t = Item::T::Titulo;
        it.a = s;
        it.linhas = 2;
        colocar(std::move(it));
    }
    void secao(const std::string& nome) // cada secao comeca numa pagina da esquerda
    {
        if (paginas.size() % 2 == 1) nova();
        nova();
        secoes.push_back({nome, static_cast<int>(paginas.size()) - 1});
        titulo(nome);
    }

    void foto(const std::string& img, const std::string& legenda, const std::string& texto, bool vazio = false)
    {
        Item it;
        it.t = Item::T::Foto;
        it.a = img;
        it.b = legenda;
        it.vazio = vazio;
        it.notas = quebrar(texto, med.textoW - med.fw - 14.f, med.s);
        it.linhas = std::max(med.fotoLinhas, static_cast<int>(it.notas.size()));
        colocar(std::move(it));
    }
    void icone(const std::string& img, const std::string& nome)
    {
        Item it;
        it.t = Item::T::Foto;
        it.mini = true;
        it.a = img;
        it.b = nome;
        it.linhas = 2;
        colocar(std::move(it));
    }
    void stat(const std::string& rotulo, const std::string& valor)
    {
        Item it;
        it.t = Item::T::Stat;
        it.a = rotulo;
        it.b = valor;
        colocar(std::move(it));
    }

    struct Pessoa { const char* chave; const char* retrato; const char* nome; const char* nota; };
    static const std::vector<Pessoa>& pessoas()
    {
        static const std::vector<Pessoa> p = {
            {"Padre", "retrato_padre.png", "Padre", "Nos chamou de madrugada e prometeu rapido demais."},
            {"Irmao", "retrato_irmao.png", "Irmao", "Guarda a porta da igreja. Mandou seguir o tapete vermelho."},
            {"Ajudante", "retrato_ajudante.png", "Ajudante", "Sorri o tempo todo. Nao gostei."},
            {"Cavaleiro", "retrato_cavaleiro.png", "Cavaleiro", "Todo mundo manda ter cuidado. Talvez devessemos ouvir."},
            {"Corvo", "retrato_corvo.png", "Corvo", "Falou em sino calado. Anotar."},
            {"Viuva", "retrato_viuva.png", "Viuva", "Perdeu a alianca do marido. Prometi achar."},
            {"Coveiro", "retrato_coveiro.png", "Coveiro", "Trinta anos cavando. Fugir dos tumulos azuis."},
            {"Bruxa", "retrato_bruxa.png", "Bruxa", "Quer tres ervas de lua. Riu quando entregou o talisma."},
            {"Menino", "retrato_thomas.png", "Menino", "Trancado em casa, com medo. O Ren quer levar um doce."},
            {"Fantasma", "retrato_fantasma.png", "Fantasma", "So repete uma frase: ainda nao e hora."},
            {"Esqueleto", "retrato_esqueleto.png", "Esqueleto", "O Ren gostou dele. Claro que gostou."},
            {"Eremita", "retrato_eremita.png", "Eremita", "Prefere a porta trancada. Medo, como todo mundo."},
            {"Estranho", "retrato_estranho.png", "Estranho", "Parado ao longe. Nao olhar direto."}};
        return p;
    }
    bool conhecida(const Pessoa& p)
    {
        return std::string(p.chave) == "Estranho" ? value("estranho_visto") != 0 : value(std::string("npc_") + p.chave) >= 1;
    }

    void montar()
    {
        med = medidas();
        tamMontado = screenSize();
        paginas.clear();
        secoes.clear();
        linhaAtual = 0;
        nova(1); // capa (pagina da esquerda)
        nova(2); // indice (pagina da direita)
        titulo("Indice");

        // ---- Caderno da Mira: entradas que se abrem com o progresso
        secao("Caderno da Mira");
        struct Entrada { bool ok; const char* titulo; const char* texto; const char* foto; const char* legenda; };
        const std::vector<Entrada> entradas = {
            {true, "A convocacao",
             "Lia, o padre nos chamou de madrugada. O Ren ainda quis negociar com o travesseiro. Vou anotar tudo aqui, assim voce tem historia pra hoje a noite.", "", ""},
            {value("lugar_vila_praca") != 0, "A vila",
             "Chegamos. Nem uma janela acesa. O Ren jura que nao tem medo. Eu finjo que acredito, e ele finge que nao me ouve respirar fundo.", "", ""},
            {value("p_relogios") != 0, "Tres e sete",
             "Acertamos os tres relogios em 3:07, a hora em que o sino calou. O Ren pulou com o tique-taque. Eu vi. Nao vou contar que eu tambem pulei.", "", ""},
            {value("p_cofre") != 0, "O cofre",
             "Abriu de primeira. Ele diz que sabia a senha. Fui eu que contei os lampioes.", "", ""},
            {value("p_combinou") != 0, "Faisca",
             "Fez-se a luz, disse o Ren. Ate que ele tem os seus momentos.", "fosforos.png", "Fogo"},
            {value("q_Viuva") != 0, "A alianca",
             "A viuva rodou a alianca nos dedos e sorriu. Por um minuto a vila pareceu menos vazia.", "alianca.png", "Achada"},
            {value("estranho_visto") != 0 || value("p_estranho") != 0, "O vulto",
             "Tem um vulto parado la longe. Combinamos: ninguem fica sozinho. Nem o Ren, nem eu.", "retrato_estranho.png", "Nao olhar"},
            {value("papel_14") != 0, "A carta do mineiro",
             "Eliseu escondeu a alianca pra ninguem tirar dela. O padre queria a mina... por que?", "bilhete.png", "Eliseu"},
            {value("p_grade") != 0, "A grade",
             "A grade da praca abriu. Falta o portao. O Ren diz que somos bons nisso. Somos.", "", ""},
            {papeisLidos() >= 12, "Doze papeis",
             "Ja li doze. A vila inteira deixou um pedido de socorro. Quem chegou foi a gente.", "", ""}};
        int abertas = 0;
        for (const Entrada& e : entradas)
        {
            if (!e.ok) continue;
            ++abertas;
            espaco();
            garantir(*e.foto ? 1 + med.fotoLinhas : 3);
            linha(Item::T::Sub, e.titulo);
            if (*e.foto) foto(e.foto, e.legenda, e.texto);
            else paragrafo(Item::T::Nota, e.texto);
        }
        espaco();
        if (abertas < static_cast<int>(entradas.size())) paragrafo(Item::T::Leve, "O resto das paginas esta em branco. Ainda.");

        // ---- Quem encontramos: polaroids com notinha
        secao("Quem encontramos");
        int conhecidas = 0;
        for (const Pessoa& p : pessoas()) conhecidas += conhecida(p) ? 1 : 0;
        linha(Item::T::Leve, frac(conhecidas, static_cast<int>(pessoas().size())) + " rostos no caderno");
        for (const Pessoa& p : pessoas())
        {
            const bool sabe = conhecida(p);
            std::string nota = p.nota;
            const std::string nome = p.nome;
            if (nome == "Viuva" && value("q_Viuva")) nota = "Achamos a alianca. Ela sorriu.";
            if (nome == "Bruxa" && value("q_Bruxa")) nota = "Entreguei as ervas. Ganhei um talisma e uma risada.";
            foto(p.retrato, sabe ? p.nome : "???", sabe ? nota : "Ainda nao nos vimos.", !sabe);
        }

        // ---- Pistas e papeis
        secao("Pistas dos puzzles");
        bool algo = false;
        for (const auto& p : pistas::todas())
            if (value(std::string("pista_") + p.id))
            {
                algo = true;
                garantir(3);
                linha(Item::T::Sub, p.titulo);
                paragrafo(Item::T::Linha, p.texto);
                espaco();
            }
        if (value("p_relogios"))
        {
            algo = true;
            linha(Item::T::Sub, "Relogios");
            paragrafo(Item::T::Linha, "Os tres relogios foram acertados em 3:07.");
        }
        if (!algo) paragrafo(Item::T::Leve, "Nada por aqui ainda. Explore a vila.");

        secao("Papeis lidos");
        algo = false;
        for (size_t i = 0; i < pistas::papeis().size(); ++i)
            if (value("papel_" + std::to_string(i + 1)))
            {
                algo = true;
                garantir(3);
                linha(Item::T::Sub, "Papel " + std::to_string(i + 1));
                paragrafo(Item::T::Linha, pistas::papeis()[i]);
                espaco();
            }
        if (!algo) paragrafo(Item::T::Leve, "Nada por aqui ainda. Explore a vila.");

        // ---- Mochila
        secao("Mochila");
        for (const auto& it : inventory().items()) icone(it.icon, it.name + "  x" + std::to_string(it.count));
        if (inventory().items().empty()) paragrafo(Item::T::Leve, "A mochila esta vazia.");

        // ---- Estatisticas
        secao("Estatisticas");
        const int         seg = value("tempo_ms") / 1000;
        const std::string tempo = std::to_string(seg / 60) + "min " + std::to_string(seg % 60) + "s";
        stat("NPCs com quem falou", frac(std::min(value("stat_npcs"), kNpcs), kNpcs));
        stat("Papeis encontrados", frac(std::min(papeisLidos(), kPapeis), kPapeis));
        stat("Objetos examinados", frac(std::min(value("stat_exame"), kExame), kExame));
        stat("Baus abertos", frac(std::min(value("stat_baus"), kBaus), kBaus));
        stat("Lugares visitados", frac(lugares(), 12));
        stat("Puzzles resolvidos", frac(pistas::puzzlesResolvidos(value("p_relogios"), value("p_cofre"), value("p_grade"),
                                                                  value("p_combinou"), value("p_estranho")), 5));
        stat("Classe", value("classe") == 1 ? "Mago" : value("classe") == 2 ? "Guerreiro" : value("classe") == 3 ? "Arqueiro" : "-");
        stat("Moedas", std::to_string(inventory().count("Moeda")));
        stat("Itens coletados", std::to_string(value("stat_itens")));
        stat("Tempo de jogo", tempo);

        if (paginas.size() % 2 == 1) nova(); // o livro sempre fecha com uma folha dupla
        sp = std::clamp(sp, 0, static_cast<int>(paginas.size()) / 2 - 1);
    }

    int espalhadas() const { return static_cast<int>(paginas.size()) / 2; }

    // ---------- abrir, fechar, virar ----------
    void abrir()
    {
        aberto = true;
        painel = 0;
        virar = 0.f;
        cursor = 0;
        sp = value("diario_spread"); // o caderno abre onde foi deixado
        montar();
        pauseGame(true);
        playSound("blip.wav", 55.f, 0.5f);
    }
    void fechar()
    {
        value("diario_spread") = sp;
        aberto = false;
        painel = 0;
        pauseGame(false);
        playSound("blip.wav", 55.f, 0.4f);
    }
    void virarPara(int novo)
    {
        if (virar > 0.f || novo < 0 || novo >= espalhadas() || novo == sp) return;
        dirVirar = novo > sp ? 1 : -1;
        animDe = sp;
        sp = novo;
        virar = 0.0001f;
        playSound("blip.wav", 45.f, 0.7f);
    }
    void irParaPagina(int pagina) { virarPara(pagina / 2); }

    static constexpr int kOpcoes = 9; // 6 secoes + Controles, Fechar, Sair
    std::string rotuloIndice(int i) const
    {
        static const char* extra[] = {"Controles", "Fechar o diario", "Sair do jogo"};
        return i < static_cast<int>(secoes.size()) ? secoes[static_cast<size_t>(i)].nome : extra[i - static_cast<int>(secoes.size())];
    }
    void ativar(int i)
    {
        const int n = static_cast<int>(secoes.size());
        if (i < n) irParaPagina(secoes[static_cast<size_t>(i)].pagina);
        else if (i == n) { painel = 4; ctlSel = 0; ctlEsperando = false; }
        else if (i == n + 1) fechar();
        else quitGame();
    }

    Ret linhaIndice(int i) const
    {
        return {med.px + med.pw + med.dentro - 6.f, med.topo + static_cast<float>(3 + 2 * i) * med.lh - 4.f, med.textoW + 12.f,
                2.f * med.lh - 4.f};
    }
    Ret botaoPagina(bool direita)
    {
        const float w = canvas().textWidth(direita ? "Avancar >" : "< Voltar", med.s) + 16.f * med.s * 0.5f;
        const float h = med.lh + 4.f, y = med.py + med.ph - 15.f * med.s;
        return {direita ? med.px + 2.f * med.pw - med.fora - w : med.px + med.fora, y, w, h};
    }
    static bool dentroDe(const Ret& r, Vec2 m) { return m.x >= r.x && m.x <= r.x + r.w && m.y >= r.y && m.y <= r.y + r.h; }

    // ---------- desenho ----------
    void tx(const std::string& s, float x, float y, Cor c, float esc) { drawText(s, std::floor(x), std::floor(y), c, esc); }

    void polaroid(const std::string& img, const std::string& legenda, float x, float y, bool vazio)
    {
        const Medidas& m = med;
        drawRect(x + 4.f, y + 4.f, m.fw, m.fh, {0, 0, 0, 60});
        drawRect(x, y, m.fw, m.fh, cor::moldura, cor::molduraBorda, 1.f);
        drawRect(x + m.pad, y + m.pad, m.ps, m.ps, vazio ? cor::fotoVazia : cor::foto);
        if (vazio)
        {
            const float e = m.s * 3.f;
            tx("?", x + m.pad + (m.ps - 6.f * e) / 2.f, y + m.pad + (m.ps - 8.f * e) / 2.f, cor::leve, e);
        }
        else if (!img.empty())
            drawImage(img, std::floor(x + m.pad), std::floor(y + m.pad), m.ps, m.ps);
        float e = m.s;
        if (canvas().textWidth(legenda, e) > m.fw - 2.f) e = std::max(1.f, m.s - 1.f);
        tx(legenda, x + (m.fw - canvas().textWidth(legenda, e)) / 2.f, y + m.pad + m.ps + 2.f * m.s + (8.f * m.s - 8.f * e) / 2.f, cor::tinta, e);
        drawRect(std::floor(x + m.fw / 2.f - 7.f * m.s), std::floor(y - 2.f * m.s), 14.f * m.s, 4.f * m.s, cor::fita, cor::fitaBorda, 1.f);
    }

    void desenharItens(const Pagina& p, float x, float w)
    {
        const Medidas& m = med;
        for (const Item& it : p.itens)
        {
            const float y = m.topo + static_cast<float>(it.linha) * m.lh;
            switch (it.t)
            {
            case Item::T::Titulo:
            {
                const float e = m.s + 1.f;
                tx(it.a, x, y, cor::titulo, e);
                drawRect(std::floor(x), std::floor(y + 8.f * e + 3.f), std::min(w, canvas().textWidth(it.a, e)), 2.f, cor::titulo);
                break;
            }
            case Item::T::Sub: tx("* " + it.a, x, y, cor::sub, m.s); break;
            case Item::T::Linha: tx(it.a, x, y, cor::tinta, m.s); break;
            case Item::T::Nota: tx(it.a, x, y, cor::nota, m.s); break;
            case Item::T::Leve: tx(it.a, x, y, cor::leve, m.s); break;
            case Item::T::Stat:
                tx(it.a, x, y, cor::tinta, m.s);
                tx(it.b, x + w - canvas().textWidth(it.b, m.s), y, cor::verde, m.s);
                break;
            case Item::T::Foto:
                if (it.mini)
                {
                    const float mp = 16.f * (m.s >= 2.f ? 2.f : 1.f);
                    drawRect(x, y, mp, mp, cor::foto, cor::molduraBorda, 1.f);
                    if (!it.a.empty()) drawImage(it.a, std::floor(x), std::floor(y), mp, mp);
                    tx(it.b, x + mp + 12.f, y + (mp - 8.f * m.s) / 2.f, cor::tinta, m.s);
                }
                else
                {
                    polaroid(it.a, it.b, x, y, it.vazio);
                    for (size_t i = 0; i < it.notas.size(); ++i)
                        tx(it.notas[i], x + m.fw + 14.f, y + static_cast<float>(i) * m.lh, it.vazio ? cor::leve : cor::nota, m.s);
                }
                break;
            }
        }
    }

    void desenharCapa(float pxp, float x, float w)
    {
        const Medidas& m = med;
        drawRect(pxp + 14.f, m.py + 14.f, m.pw - 28.f, m.ph - 28.f, {0, 0, 0, 0}, cor::titulo, 2.f);
        auto centro = [&](const std::string& s, float y, Cor c, float e) { tx(s, x + (w - canvas().textWidth(s, e)) / 2.f, y, c, e); };
        centro("O SINO", m.topo + 2.f * m.lh, cor::titulo, m.s + 2.f);
        centro("CALADO", m.topo + 2.f * m.lh + 12.f * m.s + 6.f, cor::titulo, m.s + 2.f);
        centro("Caderno da Mira", m.topo + 7.f * m.lh, cor::tinta, m.s);
        const float fy = m.topo + 9.f * m.lh, gap = 20.f, fx = x + (w - (m.fw * 2.f + gap)) / 2.f;
        polaroid("retrato_aren.png", "Aren", fx, fy, false);
        polaroid("retrato_mira.png", "Mira", fx + m.fw + gap, fy, false);
        float y = fy + m.fh + m.lh;
        for (const std::string& l : quebrar("Para a Lia, que nao dorme sem historia.", w - 20.f, m.s))
        {
            centro(l, y, cor::nota, m.s);
            y += m.lh;
        }
    }

    void desenharIndice(float x, float w)
    {
        const Medidas& m = med;
        for (int i = 0; i < kOpcoes; ++i)
        {
            const Ret  r = linhaIndice(i);
            const bool on = i == cursor;
            if (on) drawRect(r.x, r.y, r.w, r.h, cor::destaque);
            const float ty = r.y + (r.h - 8.f * m.s) / 2.f;
            tx((on ? "> " : "  ") + rotuloIndice(i), x, ty, on ? cor::titulo : cor::tinta, m.s);
            if (i < static_cast<int>(secoes.size()))
            {
                const std::string n = std::to_string(secoes[static_cast<size_t>(i)].pagina + 1);
                tx(n, x + w - canvas().textWidth(n, m.s), ty, cor::leve, m.s);
            }
        }
        const float y = m.topo + static_cast<float>(3 + 2 * kOpcoes + 1) * m.lh;
        tx("Setas: virar a pagina", x, y, cor::leve, m.s);
        tx("Tab ou Esc: fechar", x, y + m.lh, cor::leve, m.s);
    }

    void desenharPagina(int idx)
    {
        if (idx < 0 || idx >= static_cast<int>(paginas.size())) return;
        const Medidas& m = med;
        const Pagina&  p = paginas[static_cast<size_t>(idx)];
        const bool     esq = idx % 2 == 0;
        const float    pxp = esq ? m.px : m.px + m.pw, x = pxp + (esq ? m.fora : m.dentro);
        if (p.tipo != 1)
            for (int r = 0; r < m.linhas; ++r) // pauta do caderno
                drawRect(pxp + 8.f, std::floor(m.topo + static_cast<float>(r) * m.lh + 9.f * m.s), m.pw - 16.f, 1.f, cor::pauta);
        if (p.tipo == 1) desenharCapa(pxp, x, m.textoW);
        desenharItens(p, x, m.textoW);
        if (p.tipo == 2) desenharIndice(x, m.textoW);
        if (p.tipo != 1)
        {
            const std::string n = "- " + std::to_string(idx + 1) + " -";
            tx(n, pxp + (m.pw - canvas().textWidth(n, m.s)) / 2.f, m.py + m.ph - 15.f * m.s + 2.f * m.s, cor::leve, m.s);
        }
    }

    void desenharLivro()
    {
        const Medidas& m = med;
        const Vec2     t = screenSize();
        const float    cx = m.px + m.pw;
        drawRect(0, 0, t.x, t.y, cor::fundo);
        drawRect(m.bx + 8.f, m.by + 10.f, m.bw, m.bh, cor::sombra);
        drawRect(m.bx, m.by, m.bw, m.bh, cor::couro, cor::couroEscuro, 3.f);
        drawRect(m.bx + 3.f, m.by + 3.f, m.bw - 6.f, m.bh - 6.f, {0, 0, 0, 0}, cor::leve, 1.f);
        drawRect(m.px, m.py, m.pw, m.ph, cor::papelE);
        drawRect(cx, m.py, m.pw, m.ph, cor::papelD);
        drawRect(m.px, m.py + 3.f, 3.f, m.ph - 6.f, cor::borda); // folhas empilhadas nas bordas
        drawRect(cx + m.pw - 3.f, m.py + 3.f, 3.f, m.ph - 6.f, cor::borda);

        int esquerda = sp * 2, direita = sp * 2 + 1;
        if (virar > 0.f) // durante a virada: a pagina nova aparece por baixo da folha que gira
        {
            esquerda = dirVirar > 0 ? animDe * 2 : sp * 2;
            direita = dirVirar > 0 ? sp * 2 + 1 : animDe * 2 + 1;
        }
        desenharPagina(esquerda);
        desenharPagina(direita);

        for (int i = 0; i < 8; ++i) // sombra da lombada
        {
            const auto a = static_cast<std::uint8_t>(46 - i * 5);
            drawRect(cx - static_cast<float>(i + 1) * 3.f, m.py, 3.f, m.ph, {70, 44, 24, a});
            drawRect(cx + static_cast<float>(i) * 3.f, m.py, 3.f, m.ph, {70, 44, 24, a});
        }
        drawRect(cx - 1.f, m.py, 2.f, m.ph, cor::lombada);

        if (virar > 0.f)
        {
            const float f = std::abs(std::cos(3.14159265f * std::min(1.f, virar / kVirar)));
            const bool  naDireita = (dirVirar > 0) == (virar / kVirar < 0.5f);
            const float w = std::floor(m.pw * f), x = naDireita ? cx : cx - w;
            drawRect(x, m.py, w, m.ph, cor::folha);
            if (w > 10.f)
                for (int r = 0; r < m.linhas; ++r)
                    drawRect(x + 4.f, std::floor(m.topo + static_cast<float>(r) * m.lh + 9.f * m.s), w - 8.f, 1.f, cor::pauta);
            drawRect(naDireita ? x + w - 3.f : x, m.py, 3.f, m.ph, {0, 0, 0, 55});
        }

        drawRect(std::floor(cx + m.pw * 0.62f), m.py + m.ph - 17.f * m.s, 10.f, 17.f * m.s + 8.f * m.s, cor::marcador); // fita marcadora (sai por baixo)

        const Vec2 mouse = uiMouse();
        for (const bool direitaBtn : {false, true})
        {
            const Ret  r = botaoPagina(direitaBtn);
            const bool ativo = direitaBtn ? sp < espalhadas() - 1 : sp > 0;
            const bool sobre = ativo && dentroDe(r, mouse);
            drawRect(r.x, r.y, r.w, r.h, !ativo ? cor::botaoOff : sobre ? cor::botaoSobre : cor::botao, cor::couroEscuro, 1.f);
            const std::string s = direitaBtn ? "Avancar >" : "< Voltar";
            tx(s, r.x + (r.w - canvas().textWidth(s, med.s)) / 2.f, r.y + (r.h - 8.f * med.s) / 2.f, ativo ? cor::papelE : cor::leve, med.s);
        }
    }

    // ---------- entrada ----------
    void entrada()
    {
        if (keyPressed(Key::Escape) || keyPressed(Key::Tab)) { fechar(); return; }
        const Vec2 mouse = uiMouse();
        const bool clique = game().input().wasMousePressed(MouseButton::Left);
        if (keyPressed(Key::Left) || keyPressed(Key::A)) virarPara(sp - 1);
        if (keyPressed(Key::Right) || keyPressed(Key::D)) virarPara(sp + 1);
        if (clique && dentroDe(botaoPagina(false), mouse)) virarPara(sp - 1);
        if (clique && dentroDe(botaoPagina(true), mouse)) virarPara(sp + 1);

        if (sp == 0 && virar == 0.f) // indice: W/S + Enter ou mouse
        {
            if (keyPressed(Key::Up) || keyPressed(Key::W)) cursor = (cursor + kOpcoes - 1) % kOpcoes;
            if (keyPressed(Key::Down) || keyPressed(Key::S)) cursor = (cursor + 1) % kOpcoes;
            const bool mexeu = mouse.x != ultimoMouse.x || mouse.y != ultimoMouse.y;
            for (int i = 0; i < kOpcoes; ++i)
                if (dentroDe(linhaIndice(i), mouse))
                {
                    if (mexeu) cursor = i;
                    if (clique) { cursor = i; ativar(i); return; }
                }
            if (keyPressed(Key::Enter) || keyPressed(Key::Space) || keyPressed(Key::Z)) ativar(cursor);
        }
        ultimoMouse = mouse;
    }

    void onStart() override
    {
        self.setSolid(false);
        carregarControles();
        hideText("dica");
        int& v = value("lugar_" + game().scene().name()); // marca a cena como visitada
        v = 1;
    }

    void onUI(float dt) override
    {
        if (!aberto)
        {
            value("tempo_ms") += static_cast<int>(dt * 1000.f);
            if (keyPressed(Key::Tab)) abrir();
            return;
        }
        if (painel == 4) // tela de controles (com remapeamento), por cima do livro
        {
            if (telaControles(false)) painel = 0;
            return;
        }
        const Vec2 t = screenSize();
        if (t.x != tamMontado.x || t.y != tamMontado.y) montar(); // janela mudou de tamanho
        if (virar > 0.f)
        {
            virar += dt;
            if (virar >= kVirar) virar = 0.f;
        }
        entrada(); // durante a virada, virarPara() ignora novos pedidos
        if (!aberto || painel == 4) return;
        desenharLivro();
    }
};

EASYRPG_SCRIPT(MenuPausa)
