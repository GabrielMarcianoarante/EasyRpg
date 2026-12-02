// Momentos de humanizacao da dupla (Aren e Mira) durante a exploracao da Vila e das casas.
// Fica numa entidade vazia chamada "momentos" em cada cena da Vila (como o ObjetivoVila).
//
// - Comentarios curtos aparecem num balao NAO-bloqueante: o jogo continua rodando.
// - Cada momento acontece UMA vez (guardado em value("m_...")), entao nada se repete nem enche a tela.
// - Quem fala e sempre pelo NOME (Aren/Mira), nunca pela classe: serve para qualquer escolha de Mago,
//   Guerreiro ou Arqueiro e para o futuro modo de 2 jogadores.
// - Os assuntos nunca se empilham: um so fala por vez e ha um respiro (kFolga) entre uma conversa e outra.
// - Quem para um instante (kParado) ou explora sem pressa ganha uma CONVERSA DE DESCANSO: a vida, os medos e os
//   motivos dos dois, em ordem e liberadas conforme o progresso. No maximo uma por visita a cada lugar.
// - Fatos ja vividos voltam nas falas: classe escolhida, favores aos moradores, o Estranho, erros nos puzzles.
// Para um momento novo, acrescente uma linha em montar() (progresso/NPC), entrada(), ambiente() ou conversas().
// Quem sao Aren e Mira (e o que ja foi contado de cada um): veja Dupla.hpp. Sem acentos (a fonte nao tem).
#include <EasyRPG.hpp>
#include "Dupla.hpp"
#include <cmath>
#include <functional>

class Momentos : public easyrpg::Script
{
    using Falas = std::vector<dupla::Fala>;
    struct Gatilho { std::string id; std::function<bool()> quando; Falas falas; std::function<Falas()> gerar; };
    struct Ambiente { std::string id; Falas falas; };
    struct Descanso { int progresso; Falas falas; }; // so entra quando ha puzzles resolvidos suficientes

    std::vector<Gatilho>  gatilhos;
    std::vector<Ambiente> ambientes;
    std::vector<Descanso> descansos;
    float ocioso = 0.f;           // tempo explorando sem nenhum comentario
    float folga = 2.5f;           // respiro antes do proximo assunto (a chegada sempre vem primeiro)
    float parado = 0.f;           // tempo com o jogador sem se mexer
    float ux = 0.f, uy = 0.f;
    bool  temUltima = false, descansou = false; // descansou: ja houve conversa de descanso nesta visita
    dupla::Fala atual;            // balao na tela
    bool  mostrando = false;
    float restante = 0.f, pausa = 0.f;

    static constexpr float kAmbiente = 55.f; // segundos explorando ate um comentario espontaneo
    static constexpr float kParado = 9.f;    // segundos parado ate uma conversa de descanso
    static constexpr float kFolga = 8.f;     // respiro entre um assunto e outro

    bool aqui(const char* prefixo) const { return game().scene().name().rfind(prefixo, 0) == 0; }
    int& marca(const std::string& id) { return value("m_" + id); }
    bool tem(const char* item) { return inventory().has(item); }
    bool fez(const char* chave) { return value(chave) != 0; }
    bool exploracao() const { return aqui("vila_") || aqui("casa_"); }
    int  progresso() // puzzles do capitulo 1 ja resolvidos
    {
        int n = 0;
        for (const char* c : {"p_relogios", "p_cofre", "p_grade", "p_combinou", "p_estranho"})
            n += fez(c) ? 1 : 0;
        return n;
    }

    void enfileirar(const Falas& falas)
    {
        for (const auto& f : falas)
            dupla::comentar(f.quem, f.texto);
        ocioso = 0.f;
    }

    static dupla::Fala A(const char* t) { return {dupla::kJ1, t}; }
    static dupla::Fala M(const char* t) { return {dupla::kJ2, t}; }

    // ---------- chegada em cada lugar (so na primeira vez) ----------
    bool entrada(std::string& id, Falas& falas)
    {
        const std::string cena = game().scene().name();
        if (cena == "mansao")
        {
            id = "ent_mansao";
            falas = {A("Mais cinco minutinhos... Mi, por que esta me olhando assim?"),
                     M("Porque o padre nos chamou de madrugada e voce negocia com o travesseiro."),
                     A("Ele e o unico que nunca me contradiz."),
                     M("Levanta, Ren. Ninguem chama a gente a essa hora por coisa pequena.")};
        }
        else if (cena == "vila2")
        {
            id = "ent_vila2";
            falas = {M("Esta estrada nao tem nem um passarinho, Ren."),
                     A("Quem precisa de passarinho com uma nevoa tao simpatica?"),
                     M("Fica onde eu possa te ver.")};
        }
        else if (cena == "mansao_bd")
        {
            id = "ent_mansao_bd";
            falas = {A("Mi, essa mansao e maior que a vila inteira."), M("E tem luz acesa. Alguem cuida das aparencias."),
                     A("Eu cuido das minhas na entrada. Sorria.")};
        }
        else if (cena == "mansao_bd_interior")
        {
            id = "ent_mansao_bd_int";
            falas = {M("Nenhum criado, nenhum eco. A casa esta nos esperando."), A("Que anfitriao mal-educado. Nem uma vela acesa.")};
        }
        else if (cena == "mina")
        {
            id = "ent_mina";
            falas = {M("Ren, voce esta suando."), A("E o escuro. Gruta e so um porao com ambicao."),
                     M("Entao fica colado em mim. Eu enxergo por nos dois.")};
        }
        else if (cena == "vila_praca")
        {
            id = "ent_vila_praca";
            falas = {A("A vila e menor do que eu imaginava."), M("E mais silenciosa. Nem uma janela acesa, reparou?"),
                     A("Reparei. Fica perto, Mi.")};
        }
        else if (cena == "vila_esquerda")
        {
            id = "ent_vila_esquerda";
            falas = {M("Estas casas parecem nos observar, Ren."), A("Se alguma piscar, eu grito primeiro. Prometo.")};
        }
        else if (cena == "vila_direita")
        {
            id = "ent_vila_direita";
            falas = {A("Cheiro de terra molhada... e de problema."), M("Nao brinque com isso. Olhe com calma.")};
        }
        else if (aqui("casa_"))
        {
            id = "ent_casa";
            falas = {A("Eu entro primeiro."), M("Nem pensar. Entramos juntos.")};
        }
        return !id.empty();
    }

    // ---------- progresso, itens, puzzles e conversas ----------
    void montar()
    {
        auto g = [this](const char* id, std::function<bool()> quando, Falas falas) {
            gatilhos.push_back({id, std::move(quando), std::move(falas), nullptr});
        };
        auto npc = [this](const char* nome) { return [this, nome] { return value(std::string("npc_") + nome) >= 1; }; };

        // comeco da jornada: o que o padre prometeu
        g("bencao", [this] { return aqui("mansao") && tem("Bencao"); },
          {M("\"O rei saberia recompensar.\" Ele prometeu rapido demais."),
           A("Mi, deixa a gente ter um pouco de esperanca. So um pouco."),
           M("Esperanca eu tenho. Confianca eu guardo pra depois.")});

        // a escolha de equipamento (vale para qualquer classe, e para os dois): so depois que a despedida acabou
        gatilhos.push_back({"classe", [this] { return value("classe") != 0 && exploracao() && !aqui("vila_praca"); }, {},
                            [this] { return falasClasse(); }});

        // papeis
        g("papel1", [this] { return inventory().count("Papel") >= 1; },
          {M("Alguem escreveu isto com medo. A letra treme."), A("Guarde. Pista e pista.")});
        g("papel6", [this] { return inventory().count("Papel") >= 6; },
          {A("Seis papeis. Ja deu pra entender alguma coisa?"), M("Quase. Falta o fio que une tudo.")});
        g("papel12", [this] { return inventory().count("Papel") >= 12; },
          {M("Doze pedacos. A vila inteira deixou um pedido de socorro."), A("E quem chegou foi a gente. Entao vamos ate o fim.")});

        // itens e puzzles
        g("vela", [this] { return tem("Vela") || tem("VelaAcesa"); },
          {A("Uma vela! Finalmente algo util."), M("Sem fogo ela e so cera, Ren.")});
        g("fogo", [this] { return fez("p_combinou"); },
          {A("Fez-se a luz!"), M("Ate que voce tem seus momentos.")});
        g("chave_rugosa", [this] { return tem("ChaveRugosa"); },
          {M("Uma chave largada ao ar livre. Ninguem perde uma chave assim."), A("Entao e armadilha ou e presente."),
           M("Nesta vila, provavelmente as duas.")});
        g("relogios", [this] { return fez("p_relogios"); },
          {A("Eu quase pulei com esse tique-taque."), M("Voce pulou, Ren. Eu vi."), A("Foi um pulo... estrategico.")});
        g("cofre", [this] { return fez("p_cofre"); },
          {A("Abriu de primeira! Eu sabia!"), M("Voce nao sabia. Eu contei tudo."), A("Trabalho em equipe, entao."),
           M("...Trabalho em equipe.")});
        g("medalhao_dir", [this] { return tem("MedalhaoDireito"); },
          {M("Um medalhao a mais. Estamos chegando la."), A("Juntos, como sempre.")});
        g("estranho_visto", [this] { return fez("estranho_visto") && !fez("p_estranho"); },
          {M("Ren... aquele vulto parado la longe. Nao olhe direto."), A("Nao estou olhando. Estou olhando muito de lado."),
           M("...Fica perto.")});
        g("estranho", [this] { return fez("p_estranho"); },
          {M("Voce viu aquilo tambem, ne?"), A("Vi. Se ele voltar, ninguem fica sozinho."), M("Combinado.")});
        g("estranho_2", [this] { return value("estranho_vezes") >= 2; },
          {M("De novo. Ele escolhe quando aparecer."), A("Mi, voce esta bem? Sua mao esta gelada."),
           M("Estou. So... nao se afaste."), A("Nao saio do seu lado. Nem pra ver a lua.")});
        g("laje_erro", [this] { return aqui("vila_praca") && value("tumbas_erros") >= 1; },
          {A("Tudo apagou! Eu pisei de leve, juro."), M("Respira. Foi so a ordem. Ninguem se machucou."),
           A("Eu sei. So que uma laje brilhar sozinha ja me assustou o bastante.")});
        g("laje_erro3", [this] { return aqui("vila_praca") && value("tumbas_erros") >= 3; },
          {M("Vamos assim: eu conto a ordem, voce pisa."), A("Divisao de trabalho! Pisar eu sei."),
           M("Foi o que eu pensei.")});
        g("mina_erro", [this] { return aqui("mina") && value("mina_erros") >= 1; },
          {M("Apagaram todas. Respira, Ren, foi so a ordem."), A("Eu respiro. Estou so... respirando alto.")});
        g("dois_medalhoes", [this] { return aqui("vila_praca") && tem("MedalhaoEsquerdo") && tem("MedalhaoDireito") && !fez("p_grade"); },
          {M("Os dois medalhoes estao conosco. Falta a grade do portao."), A("Entao vamos acender aquelas lajes.")});
        g("grade", [this] { return aqui("vila_praca") && fez("p_grade"); },
          {A("A grade abriu! Somos bons nisso."), M("Somos. Mas o portao ainda espera.")});

        // conversas com os moradores (so uma reacao por morador)
        g("npc_cavaleiro", npc("Cavaleiro"), {A("Todo mundo aqui manda a gente tomar cuidado."), M("Talvez devessemos escutar.")});
        g("npc_corvo", npc("Corvo"), {A("Um corvo falante. Hoje ja vi de tudo."), M("Ele disse \"sino calado\". Guarde isso."), A("Guardado. Na cabeca, que papel eu nao tenho.")});
        g("npc_viuva", npc("Viuva"), {M("Pobre mulher. Vamos achar essa alianca."), A("Claro que vamos. Nem e pergunta.")});
        g("npc_coveiro", npc("Coveiro"), {A("Trinta anos cavando. Eu desistiria em tres."), M("Voce desiste ate de arrumar a cama."), A("...Ponto pra voce.")});
        g("npc_bruxa", npc("Bruxa"), {A("Ela nos cheirou, Mi. Cheirou mesmo."), M("Tres ervas de lua. Sem discutir, ta?"), A("Eu nunca discuto."), M("Ren.")});
        g("npc_menino", npc("Menino"), {M("Coitadinho, trancado em casa com tanto medo."), A("Quando isso acabar, eu levo um doce pra ele."), M("Eu ajudo a escolher.")});
        g("npc_fantasma", npc("Fantasma"), {A("Sempre soube que um dia ia conversar com um fantasma."), M("Foi educado, pelo menos. Os vivos nem sempre sao.")});
        g("npc_esqueleto", npc("Esqueleto"), {A("Eu gostei dele."), M("Claro que gostou.")});
        g("carta_eliseu", [this] { return value("papel_14") != 0; },
          {M("Essa carta e do marido da viuva. Ele escondeu a alianca de proposito, Ren."), A("Escondeu de quem? E por que o padre queria a mina?")});
        g("viuva_ok", [this] { return fez("q_Viuva"); },
          {A("Viu o rosto dela quando achou a alianca?"), M("Vi. A vila pareceu menos vazia por um minuto."),
           A("Mi, voce esta sensivel."), M("Nao se acostume.")});
        g("coveiro_ok", [this] { return fez("q_Coveiro"); },
          {M("Nao dormir perto dos tumulos azuis. Anotado."), A("Nem ia dormir. ...A nao ser num bancozinho."),
           M("Voce dormiu em cima da mochila ontem, Ren."), A("Aquilo foi cansaco legitimo.")});
        g("bruxa_ok", [this] { return fez("q_Bruxa"); },
          {A("Talisma de bruxa no bolso. Me sinto quase protegido."), M("Quase. Ela riu quando entregou, Ren."),
           A("Entao e protecao e pegadinha. Combina com a vila.")});
        g("npc_eremita", npc("Eremita"), {A("Prefere a porta trancada a nossa companhia. Ofensivo."), M("Ele so tem medo, Ren. Como todo mundo aqui.")});
    }

    // ---------- a escolha de classe, comentada pelos dois (sem dizer quem empunha o que) ----------
    Falas falasClasse()
    {
        switch (value("classe"))
        {
        case 1: return {M("Um cajado. Nao e muito, mas ilumina corredor escuro."),
                        A("E se a luz piscar, eu fecho os olhos e digo que foi planejado.")};
        case 2: return {A("Uma espada! Se algo pular em cima da gente, ja temos resposta."), M("Que seja uma resposta educada, Ren.")};
        default: return {M("Um arco. Distancia e uma boa amiga."), A("Distancia e um otimo plano de fuga. Anota ai, Mi.")};
        }
    }

    // ---------- conversas de descanso: quem sao eles. Em ordem; cada uma espera o progresso indicado ----------
    void conversas()
    {
        descansos = {
            {0, {A("Mi, se tudo isso acabar bem, o que voce faria primeiro?"), M("Dormiria ate o sol ficar alto. E voce?"),
                 A("Acenderia o forno da padaria da minha mae. Esta apagado ha anos."),
                 M("Voce nunca disse que ela tinha uma padaria."),
                 A("Eu falo muito e conto pouco. A recompensa do rei e por ela."),
                 M("Entao a gente cobra essa recompensa. Com juros.")}},
            {1, {A("Voce anota ate o que eu falo dormindo, ne?"), M("Principalmente isso. Material de primeira."),
                 A("Pra quem e tanta anotacao?"),
                 M("Pra Lia, minha irma. Quando eu voltar, leio tudo pra ela. Ela nao dorme sem historia."),
                 A("Entao vamos dar uma boa. Com final feliz."), M("Com final feliz. Eu me recuso a escrever outro.")}},
            {1, {M("Voce esta calado demais pra quem nunca para de falar."), A("Estou economizando piada. O estoque anda baixo."),
                 M("Ren."),
                 A("Ta bom. Eu tenho medo de escuro. Fiquei preso no porao da padaria uma noite inteira. Tinha oito anos."),
                 M("Por que nunca me contou? Eu teria carregado uma lamparina a mais."),
                 A("Porque ai voce ia ver que as piadas sao so barulho pra espantar o medo."),
                 M("Eu sempre soube. Rio porque e mais facil do que admitir que eu tambem tenho.")}},
            {2, {A("Lembra de como a gente se conheceu?"), M("Voce tentou me defender de um ladrao na feira."),
                 A("E ele era o dono da barraca."), M("Eu paguei a sua multa."),
                 A("E eu paguei o seu jantar. Melhor acordo da minha vida."),
                 M("Foi o unico acordo que voce nao tentou renegociar.")}},
            {3, {M("Ren, quando eu pedir pra voce ficar atras de mim, me escuta."), A("Voce nunca pede isso. Quem pede sou eu."),
                 M("Eu sei. E toda vez que voce pede, eu fico rezando por dentro."), A("...Eu nao sabia."),
                 M("Entao combina: se um cair, o outro nao vira heroi sozinho. Volta junto."),
                 A("Combinado. Ninguem fica pra tras.")}},
            {4, {A("Depois daquele portao, tudo que a gente achar, a gente divide."), M("Ate o medo?"),
                 A("Principalmente o medo. Rende mais quando e dividido."), M("Isso nao faz sentido nenhum."),
                 A("Faz sim."), M("...Faz sim.")}},
        };
    }

    // ---------- conversa espontanea de quem explora sem pressa ----------
    void ambiente()
    {
        const std::string cena = game().scene().name();
        if (cena == "mansao")
            ambientes.push_back({"amb_mansao", {A("Mi, o padre nos chamou de madrugada. Ele nunca chamou ninguem por nada."), M("E sorriu quando a gente entrou. Ninguem sorri as quatro da manha."), A("Entao ele ja sabia que a gente vinha.")}});
        else if (cena == "vila2")
            ambientes.push_back({"amb_vila2", {A("Mi, a nevoa abriu na nossa frente e fechou atras. Percebeu?"), M("Percebi. Nao e vento. Ela escolhe quem passa."), A("E a gente passou. Isso nao me conforta.")}});
        else if (cena == "mansao_bd")
            ambientes.push_back({"amb_mansao_bd", {A("O padre falou desse homem como um ajudante. Essa casa nao e de ajudante."), M("E de quem manda no padre. Ou de quem manda nele sem ele saber."), A("Prefiro nao descobrir qual das duas.")}});
        else if (cena == "mina")
            ambientes.push_back({"amb_mina", {A("Mi, as marcas de picareta no teto sao de baixo para cima."), M("Alguem tentou sair daqui. Nao entrar."), A("Entao os mineiros nao se perderam. Foram deixados.")}});
        else if (cena == "vila_praca")
        {
            ambientes.push_back({"amb_praca1", {A("Mi, quantas lapides novas voce contou?"), M("Doze. Todas com a terra ainda mole."), A("Essa vila enterra mais rapido do que as pessoas morrem.")}});
            ambientes.push_back({"amb_praca2", {M("Obrigada por vir comigo. Eu nunca disse isso."), A("Nao precisa dizer. Eu viria de qualquer jeito.")}});
        }
        else if (cena == "vila_esquerda")
            ambientes.push_back({"amb_esquerda", {A("Essa casa esta arrumada demais. Cama feita, prato na mesa."), M("Quem some no meio do jantar nao arruma a cama."), A("Alguem arrumou depois. Para a vila parecer normal.")}});
        else if (cena == "vila_direita")
            ambientes.push_back({"amb_direita", {M("Ren, se eu sumir no escuro, nao entre em panico."), A("Tarde demais. Ja estou em panico."), M("Entao olhe pro chao, nao pro escuro. Eu estou aqui.")}});
    }

    // Chamado a CADA vez que o jogador chega nesta cena (a 1a vez e as voltas). O Momentos de cada cena continua
    // existindo depois que voce sai, entao aqui se limpa tudo o que sobrou da cena anterior: balao, fila e
    // timers. Assim os dois nunca continuam falando de um lugar onde voce ja nao esta.
    void aoEntrar()
    {
        dupla::cenaAtiva() = game().scene().name();
        dupla::fila().clear();
        cancelTimers();
        mostrando = false;
        pausa = 0.f;
        folga = 2.5f;
        ocioso = 0.f;
        parado = 0.f;
        temUltima = false;
        descansou = false; // uma conversa de descanso por visita
        std::string       id;
        Falas             falas;
        const std::string cena = game().scene().name();
        // Voltando a praca depois de explorar uma das pontas da vila: reencontro (uma vez).
        if (cena == "vila_praca" && marca("ent_vila_praca") && (marca("ent_vila_esquerda") || marca("ent_vila_direita")) && !marca("reencontro"))
        {
            after(1.4f, [this] {
                marca("reencontro") = 1; // so conta como feito quando a fala realmente entra
                enfileirar({A("Mi! Voltou inteira. Que alivio."), M("Eu disse que ficava bem. Voce e que faz careta de preocupado."),
                            A("Eu nao faco careta."), M("Faz sim.")});
            });
        }
        else if (entrada(id, falas) && !marca(id))
            after(1.4f, [this, id, falas] {
                marca(id) = 1;
                enfileirar(falas);
            });
    }

    void onStart() override
    {
        montar();
        ambiente();
        conversas();
        aoEntrar();
    }

    // Mede quanto tempo o jogador esta parado (para as conversas de descanso).
    void acompanharParado(float dt)
    {
        const Sprite p = find("player");
        if (!p)
            return;
        const Vec2 q = p.position();
        if (temUltima && std::fabs(q.x - ux) < 0.5f && std::fabs(q.y - uy) < 0.5f)
            parado += dt;
        else
            parado = 0.f;
        ux = q.x;
        uy = q.y;
        temUltima = true;
    }

    // Proxima conversa de descanso, se o lugar e seguro e o progresso ja permite. Uma por visita.
    bool tentarDescanso()
    {
        if (descansou || !(exploracao() || aqui("mansao") || aqui("vila2")))
            return false;
        const std::size_t n = static_cast<std::size_t>(std::max(0, value("m_descanso")));
        if (n >= descansos.size() || progresso() < descansos[n].progresso)
            return false;
        value("m_descanso") += 1;
        descansou = true;
        parado = 0.f;
        enfileirar(descansos[n].falas);
        return true;
    }

    void onUpdate(float dt) override
    {
        if (dupla::cenaAtiva() != game().scene().name())
            aoEntrar();
        if (dialogueOpen() || gamePaused() || value("cutscene"))
            return;
        if (folga > 0.f)
            folga -= dt;
        acompanharParado(dt);
        const bool livre = !mostrando && dupla::fila().empty();
        if (!livre)
            return;
        if (folga <= 0.f)
        {
            for (auto& gat : gatilhos)
            {
                if (marca(gat.id) || !gat.quando())
                    continue;
                marca(gat.id) = 1;
                enfileirar(gat.gerar ? gat.gerar() : gat.falas);
                return; // um por vez: nunca empilha dois assuntos juntos
            }
            if (parado >= kParado && tentarDescanso())
                return;
        }
        ocioso += dt;
        if (ocioso < kAmbiente || folga > 0.f)
            return;
        for (auto& a : ambientes)
        {
            if (marca(a.id))
                continue;
            marca(a.id) = 1;
            enfileirar(a.falas);
            return;
        }
        if (tentarDescanso()) // ja ouviu tudo do lugar: vem uma conversa de descanso
            return;
        ocioso = 0.f;
    }

    static std::vector<std::string> quebrar(const std::string& texto, std::size_t porLinha)
    {
        std::vector<std::string> linhas;
        std::string linha, palavra;
        for (const char c : texto + " ")
        {
            if (c != ' ') { palavra += c; continue; }
            if (!linha.empty() && linha.size() + 1 + palavra.size() > porLinha) { linhas.push_back(linha); linha.clear(); }
            linha += (linha.empty() ? "" : " ") + palavra;
            palavra.clear();
        }
        if (!linha.empty()) linhas.push_back(linha);
        return linhas;
    }

    // Balao no estilo da caixa de dialogo (8-bit), no alto da tela. Nao pausa o jogo.
    void onUI(float dt) override
    {
        if (dupla::cenaAtiva() != game().scene().name())
            aoEntrar();
        if (gamePaused())
            return; // cofre, cartao de capitulo, etc.
        auto& fila = dupla::fila();
        if (!mostrando)
        {
            if (fila.empty())
                return;
            if (pausa > 0.f) { pausa -= dt; return; }
            atual = fila.front();
            fila.pop_front();
            mostrando = true;
            restante = std::clamp(1.6f + 0.055f * static_cast<float>(atual.texto.size()), 2.8f, 6.f);
        }
        restante -= dt;
        if (restante <= 0.f)
        {
            mostrando = false;
            pausa = 0.45f;
            if (fila.empty())
                folga = kFolga; // assunto encerrado: respiro antes do proximo
            return;
        }
        const Vec2  s = screenSize();
        const float e = canvas().textScale(), linhaH = 12.f * e;
        const float largura = std::min(s.x - 24.f * e, 300.f * e);
        const auto  linhas = quebrar(atual.texto, static_cast<std::size_t>(std::max(8.f, (largura - 20.f * e) / (6.f * e))));
        const float altura = linhaH * static_cast<float>(linhas.size() + 1) + 10.f * e;
        const float x = (s.x - largura) / 2.f, y = std::max(48.f, 58.f * e); // no alto, abaixo do cartao de objetivo (nao se sobrepoem) e longe do jogador
        drawRect(x, y, largura, altura, {15, 15, 30, 225}, {230, 230, 255, 255}, 2.f);
        const easyrpg::UiColor cor = atual.quem == dupla::kJ2 ? easyrpg::UiColor{140, 200, 255, 255} : easyrpg::UiColor{255, 170, 80, 255};
        float ty = y + 6.f * e;
        if (!atual.quem.empty())
            drawText(atual.quem, x + 10.f * e, ty, cor, e);
        ty += linhaH;
        for (const auto& l : linhas)
        {
            drawText(l, x + 10.f * e, ty, {255, 255, 255, 255}, e);
            ty += linhaH;
        }
    }
};

EASYRPG_SCRIPT(Momentos)
