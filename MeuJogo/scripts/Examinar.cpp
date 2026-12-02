// Objetos para examinar: chegue perto e aperte E. O nome da entidade escolhe o texto
// (sem acentos: a fonte nao tem). "lapide_3" usa o 3o texto de "lapide" (volta ao comeco se faltar).
// Conta nas estatisticas (Tab) uma vez por objeto. Entidade sem colisor serve.
// Um texto pode ser uma conversa curta entre os dois: "Mira: ...^Aren: ..." (^ separa as falas; sem "Nome: " e narracao).
#include <EasyRPG.hpp>
#include "Dupla.hpp"

class Examinar : public easyrpg::Script
{
    std::string chave, id;
    int         n = 1;
    bool        perto = false, noCap2 = false;
    static const void*& dono() { static const void* d = nullptr; return d; }

    // Capitulo 2 (estrada, mansao do braco direito): tem as proprias versoes de simbolo, mancha, mesa etc.
    static std::vector<std::string> textosCap2(const std::string& c)
    {
        // ----- mina (capitulo 2): o acampamento dos ocultistas, ja abandonado -----
        if (c == "carrinho") return {
            "Um carrinho de minerio tombado. Em vez de pedra, esta cheio de velas de cera preta.",
            "Mira: Velas pretas num carrinho de mina?^Aren: Alguem usou a mina de esconderijo. E usou bem."};
        if (c == "marmita") return {
            "Uma marmita de lata com um pao duro dentro. O nome \"Eliseu\" esta riscado na tampa.",
            "Mira: Ele deixou o almoco. Nao pretendia demorar.^Aren: Ninguem some assim por escolha, Mi."};
        if (c == "picareta") return {"Picaretas encostadas na parede. Uma esta partida ao meio, como se tivesse sido usada para se defender."};
        if (c == "barril_mina") return {"Barris de polvora velha e carvao. Nada que ainda queime."};
        if (c == "ritual_frio") return {
            "Mira: O pentagrama esta frio. As velas ja nao tem chama e a cera esta dura.^Aren: Foram embora faz tempo.^Mira: Ou fugiram. O Eliseu descobriu isto aqui e eles correram.",
            "Cinzas e cera no centro do circulo. Quem esteve aqui limpou o que pode, mas esqueceu os riscos de cal no chao."};
        if (c == "caldeirao_mina") return {"O caldeirao esta seco. Dentro, uma crosta escura que arranha ao toque."};
        if (c == "marca_eliseu") return {
            "Entalhado na rocha: duas aliancas entrelacadas e a letra E. Alguem riscou por cima, mas a marca de baixo ainda se le.",
            "Mira: Ele gravou isto para ela, antes de descobrir o que havia aqui.^Aren: E a alianca ficou escondida no bau do menino. Tudo se liga, Mi."};
        if (c == "poca_mina") return {"Agua parada e escura. Quando me inclino, o reflexo demora um pouco para me seguir."};
        if (c == "corda_mina") return {"Uma corda presa a uma argola na rocha, cortada na ponta. Corte limpo, de faca."};
        if (c == "esqueleto_mina") return {
            "Um esqueleto preso por correntes velhas. Nao e do Eliseu: os ossos tem mais de vinte anos.",
            "Mira: Ja fizeram isto aqui antes, Ren.^Aren: Entao quem desceu hoje nao foi o primeiro. E nem o ultimo."};
        if (c == "corpo_vila") return {
            "Ossos ainda vestidos. Um avental de padeiro, uma bota de crianca. A vila disse que eles tinham ido embora.",
            "Mira: Esta de boca aberta, Ren.^Aren: Nao e a boca. Ele gritou. So que ninguem ouviu."};
        if (c == "bau_mina") return {"Um bau arrombado. Dentro, so serragem e um pedaco de pano preto."};
        // ----- capitulo 2: caminho e Mansao Braco Direito -----
        if (c == "placa") return {
            "\"VELHA ESTRADA DA MINA\" A tinta quase sumiu. Alguem riscou a palavra MINA e escreveu \"MANSAO\" por cima.",
            "\"PROPRIEDADE PARTICULAR. Visitas apenas com convite. Os intrusos nao voltam.\"^Mira: Gentil. Muito.^Aren: Escreveram a ameaca com letra bonita. Sinal de casa rica.",
            "Pregado na placa: \"Se o portao esta aberto, ja estao esperando por voce.\""};
        if (c == "carroca") return {
            "Uma carroca quebrada, com uma roda solta. A carga e so palha podre e uma caixa vazia.",
            "Mira: As marcas de roda vao so numa direcao: para a mansao. Nenhuma volta.^Aren: Deixa eu fingir que nao ouvi isso."};
        if (c == "fonte") return {
            "Mira: Seca ha anos. So folhas, musgo e uma moeda sem valor.^Aren: Entao a agua que o bilhete diz nao e daqui."};
        if (c == "estatua") return {
            "Um anjo de pedra sem cabeca. O pescoco foi quebrado com cuidado, nao pelo tempo.",
            "Aren: Ele olha para o chao... ou para onde a cabeca devia estar.^Mira: Nao brinque com isso, Ren."};
        if (c == "pentagrama") return {
            "Um circulo desenhado com algo escuro e seco, uma estrela de cinco pontas, velas de caveira nos cantos. As velas ainda estao mornas.",
            "Mira: Isso nao e arte. E um ritual, e foi feito aqui, em cima do tapete da casa.^Aren: Eu nao piso nele. Nem por um bolo de chocolate."};
        if (c == "espelho") return {
            "O espelho esta rachado de ponta a ponta. No reflexo, o quarto parece um pouco mais escuro do que e.",
            "Mira: Por um segundo achei que tinha mais alguem no reflexo.^Aren: Entao nao olha de novo. Eu olho por voce."};
        if (c == "simbolo") return {
            "Um olho dentro de um triangulo virado para baixo, pintado na parede. A tinta nao secou direito.",
            "Mira: Estou copiando no caderno. Esse desenho vai voltar a aparecer, tenho certeza."};
        if (c == "corrente") return {
            "Correntes presas a argolas na parede. Os grilhoes estao abertos... por dentro.",
            "Aren: Isso e pra prender quem? Ou pra prender o que?^Mira: Nao responde. Vamos andar."};
        if (c == "mancha") return {
            "Uma mancha escura no chao, seca, mas recente demais para ser antiga.",
            "Mira: Alguem limpou ao redor e esqueceu esta.^Aren: Gosto de saber que o mordomo tem pressa."};
        if (c == "caveira") return {
            "Uma caveira com uma vela fincada no topo. A cera ainda pinga devagar.",
            "Aren: Quem acende vela em caveira e depois sai pra tomar cha?^Mira: Alguem que quer que a gente veja."};
        if (c == "espantalho") return {
            "Um espantalho de saco e chapeu. Os remendos da roupa sao de varias cores, de varias pessoas.",
            "Mira: A costura da boca e nova.^Aren: Eu juro que ele piscou. Juro por todos os paes do mundo."};
        if (c == "urna") return {"Uma urna de pedra com uma planta seca. Em volta dela, alguem deixou ossinhos de passaro em circulo."};
        if (c == "fachada") return {
            "Aren: Duas janelas acesas. Alguem acende as luzes para nos esperar.^Mira: Ou para a gente ver que ha alguem.",
            "As cortinas do andar de cima se mexem uma vez e depois ficam imoveis."};
        if (c == "horta") return {"A horta esta toda revirada. Ha raizes arrancadas e pegadas fundas, como de alguem cavando de noite."};
        if (c == "canteiro") return {"Flores murchas em canteiros perfeitos. Alguem ainda aparou as sebes recentemente."};
        if (c == "estante") return {
            "Livros de contabilidade e sermoes. Todos tem a mesma assinatura na primeira pagina.",
            "Mira: Falta um livro aqui, o espaco ainda tem poeira nova.^Aren: Alguem leu e levou. Ou alguem esta lendo agora."};
        if (c == "lareira") return {"A lareira esta acesa, mas as brasas nao esquentam. Ha cinzas de papel queimado e um pedaco de fita preta."};
        if (c == "mesa") return {"Uma mesa posta para tres pessoas. Os pratos estao limpos, mas ainda ha vapor no ultimo."};
        if (c == "candelabro") return {"Aren: As velas estao pela metade, como se alguem tivesse acabado de sair.^Mira: Ou como se fosse voltar."};
        if (c == "cadeira") return {"Uma cadeira puxada para tras, como se alguem tivesse levantado com pressa."};
        if (c == "vaso") return {"Um vaso com uma planta que ninguem rega. Mesmo assim ela esta verde."};
        if (c == "escrivaninha") return {"Uma escrivaninha limpa demais. Uma carta repousa sobre o mata-borrao."};
        if (c == "bau") return {"Um bau sem fechadura. Dentro, so lencois dobrados e um cheiro doce de incenso."};
        if (c == "altar") return {"O altar tem a marca de uma cruz arrancada e recolocada de cabeca para baixo.", "Mira: A cera no altar e fresca.^Aren: Entao alguem reza aqui, mas nao para quem a gente imagina."};
        if (c == "bancada") return {"Bancos de madeira gastos. Nos encostos, alguem riscou nomes. Os mais antigos estao riscados por cima, um a um."};
        if (c == "trofeu") return {"Um trofeu de caca: cabecas de cervo, e entre elas, uma mascara de bronze de rosto humano.", "Aren: Quem cacou tanta coisa?^Mira: Prefiro nao saber o que foi a caca."};
        if (c == "balcao") return {"Bancadas de pedra com facas penduradas. Todas limpas. Limpas demais para uma cozinha de quem come.", "Panelas enormes, de um tamanho que alimentaria uma vila inteira."};
        if (c == "forno") return {"O forno ainda esta morno, apesar de a casa estar silenciosa e fria.", "Mira: Cheiro de pao.^Aren: Pao! ... Nao. Foco. Nao e o forno da minha mae."};
        if (c == "pia") return {"A pia esta cheia de agua parada. No fundo, algo escuro se mexe e some."};
        if (c == "cama") return {"Uma cama de casal feita com perfeicao. O travesseiro tem a marca de uma cabeca que nunca esteve la.", "Aren: Eu poderia dormir aqui.^Mira: Nem pense nisso. Nem por uma noite."};
        if (c == "armario") return {"Um guarda-roupa com tunicas pretas iguais, todas dobradas e todas manchadas na barra de vermelho escuro."};
        // ----- capitulo 2: restos da mae do Thomas (resto_1 .. resto_3) -----
        if (c == "resto") return {
            "Mira: Uma mao, entre as folhas. Presa nos dedos, uma ponta de lenco azul.^Aren: ...Nao olha, Mi.^Mira: Eu ja olhei.",
            "Mais um pedaco, cortado com cuidado, de proposito. Em volta, riscos de cal formam um circulo, igual ao do tapete da mansao.",
            "O ultimo pedaco, com um colar de ferro de mulher. O gancho do colar tem a letra T riscada."};
        return {};
    }

    static std::vector<std::string> textosDe(const std::string& c, bool cap2)
    {
        if (cap2) { auto t = textosCap2(c); if (!t.empty()) return t; }
        // ----- lado de fora -----
        if (c == "lapide") return {
            "Mira: Sem nome. A chuva apagou tudo.^Aren: Entao ninguem reclama se eu sentar um minuto.^Mira: Ren, e uma sepultura.^Aren: Um minuto de respeito, entao.",
            "Mira: \"Aqui jaz quem confiou demais.\" O resto esta riscado.^Aren: Otimo epitafio. Muito animador.^Mira: Anota: nao confiar em ninguem desta vila.^Aren: Nem em voce?^Mira: Principalmente em voce.^Aren: Justo.",
            "Mira: A terra aqui esta fofa. Cavaram faz pouco tempo.^Aren: Quanto e pouco?^Mira: Quer mesmo saber?^Aren: Nao. Mas deu uma vontade enorme de ir embora.",
            "Mira: Duas datas, com so um dia de diferenca. Uma crianca...^Aren: Vem, Mi. Nao precisa ficar olhando.^Mira: Eu sei. So preciso de um minuto.",
            "Mira: Rachada ao meio, como se algo tentasse sair.^Aren: Eu vou ficar do outro lado, ta?^Mira: Do outro lado de que?^Aren: De qualquer lado que nao tenha rachadura."};
        if (c == "cruz") return {
            "Mira: Cruz de pedra coberta de musgo. Bonita, mesmo assim.^Aren: Bonita e fria. Tudo aqui e frio.^Mira: Chega mais perto, entao.^Aren: Ja estou colado.",
            "Mira: Ha velas derretidas na base da cruz. Alguem reza aqui.^Aren: Entao ainda sobrou gente com esperanca. Fico mais tranquilo.",
            "Mira: Ela esta inclinada para o norte, para o portao do cemiterio.^Aren: Ate a cruz quer ir embora daqui. Faz sentido."};
        if (c == "tumba_azul") return {
            "Mira: Flores azuis frescas. Alguem ainda visita estes tumulos.^Aren: Ou eles estao quentes demais pra morrer. Fica atras de mim.^Mira: Nem pensar. Do lado.",
            "Aren: Quente. Um tumulo quente, Mi.^Mira: Nao encosta.^Aren: Ja encostei. Foi pouco, juro."};
        if (c == "banco") return {
            "Aren: Alguem gravou \"Esperei por voce\" neste banco. Romantico.^Mira: Ou um aviso.^Aren: Voce sabe estragar um clima.",
            "Mira: Frio, e o musgo diz que ninguem senta aqui ha anos.^Aren: Entao ninguem vai reclamar se eu...^Mira: Ren.^Aren: Estou de pe. Viu?",
            "Mira: Migalhas de pao e penas pretas debaixo do banco.^Aren: Alguem alimentava os corvos. Ou os corvos alimentavam alguem."};
        if (c == "lampiao") return {
            "Mira: Um lampiao ainda aceso. Ninguem lembra quem o acende.^Aren: Quem acende vela num lugar desses merece um aumento.^Mira: Ou um susto.",
            "Aren: A chama nao balanca nem com o vento.^Mira: Nao encosta nisso.^Aren: Nem ia. ...Quase nao ia.",
            "Mira: Ele zumbe baixinho, como se sussurrasse.^Aren: Eu so ouco meu coracao. Ele esta gritando."};
        if (c == "moita") return {
            "Aren: Uma moita espinhosa. Algo se mexeu!^Mira: Foi o vento, Ren.^Aren: O vento tem pernas?",
            "Mira: Um pedaco de tecido preto, preso nos espinhos.^Aren: Anotado. Voce sempre repara no que eu deixo passar.",
            "Mira: Cheira a ervas amargas.^Aren: Minha mae dava isso pra tosse. Eu melhorava so de medo de tomar."};
        // ----- dentro das casas -----
        if (c == "teia") return {
            "Aren: Teia tao velha que virou cortina.^Mira: Decoracao de primeira.^Aren: E sem aranha. Isso me preocupa mais.",
            "Mira: A teia treme. Nao ha aranha a vista.^Aren: Entao quem esta mexendo, Mi?^Mira: Nao responde. Segue andando."};
        if (c == "ossos") return {
            "Aren: Ossos de algum animal. Espero.^Mira: Espera? Voce nao tem certeza?^Aren: Prefiro nao confirmar. Anda.",
            "Mira: Costelas presas na parede, como enfeite.^Aren: Que gosto horrivel. Eu teria posto um quadro de flores."};
        if (c == "estante") return {
            "Aren: Frascos de ervas e liquidos coloridos. Nada que eu reconheca.^Mira: Eu reconheco um. Camomila.^Aren: Vai fazer cha em plena maldicao?^Mira: Se der tempo, vou.",
            "Aren: \"Nao beba\", escrito tres vezes. Sera que...^Mira: Nem pense.^Aren: Eu so estava olhando!",
            "Mira: Livros de receitas. Metade dos ingredientes e \"paciencia\".^Aren: Minha mae escrevia igual nos cadernos dela.^Mira: Ela parece incrivel.^Aren: E. E a gente vai reabrir aquela padaria."};
        if (c == "mesa") return {
            "Mira: Uma mesa manchada de escuro. Prefiro nao saber do que.^Aren: Concordo. Vamos nao saber juntos.",
            "Mira: Uma mesa pequena, so poeira e um circulo de cera.^Aren: Alguem jantava sozinho aqui, toda noite.^Mira: Que triste, Ren.^Aren: Eu sei. Desculpa. Estou tentando nao pensar."};
        if (c == "cadeira") return {
            "Aren: Essa cadeira range sozinha as vezes.^Mira: Voce encostou nela?^Aren: Encostei. Foi ela que gritou primeiro.",
            "Mira: Cadeira quebrada, com marcas de garra.^Aren: Garra de gato. Gato grande. Gigante. Vamos."};
        if (c == "lampada") return {
            "Mira: Uma luz azul, sem chama e sem oleo.^Aren: Eu queria uma dessas na padaria da minha mae.^Mira: Para assustar a clientela?^Aren: Para os fregueses acharem que e luxo.",
            "Mira: Ela pulsa no ritmo da minha respiracao.^Aren: Para de respirar, entao, so pra ver.^Mira: Ren!"};
        if (c == "sombra") return {"Mira: Tinha alguem ali no canto. Eu juro.^Aren: Eu acredito em voce. Vamos sair daqui, juntos."};
        if (c == "cranio") return {
            "Aren: Um cranio antigo. Falta um dente de ouro.^Mira: Nao toque. Nem pense em mexer.^Aren: ...Eu nao ia.",
            "Mira: Ossos e um cranio arrumados com cuidado. Quase carinho.^Aren: Isso e o mais assustador. O carinho."};
        if (c == "mancha") return {
            "Mira: Uma mancha vermelha, ja seca.^Aren: Tinta. Com certeza tinta.^Mira: Voce acredita nisso?^Aren: Nao. Mas me faz bem dizer.",
            "Mira: A mancha forma uma mao espalmada na parede.^Aren: Vou fingir que e arte moderna."};
        if (c == "simbolo") return {
            "Mira: Um simbolo vermelho riscado na parede. Parece que nos olha.^Aren: Tira os olhos dele. Tira.^Mira: Estou copiando no caderno.^Aren: Claro que esta.",
            "Mira: Um pentagrama. Tentaram apagar, sem sucesso.^Aren: Quem tentou apagar tem meu respeito. E minha preocupacao."};
        if (c == "lareira") return {
            "Mira: A lareira esta fria ha anos. Cinzas... e uma colher.^Aren: Alguem cozinhava quando tudo aconteceu.^Mira: Ou queimou o que nao queria lembrar.",
            "Mira: Um brinquedo de madeira, queimado pela metade.^Aren: ...Tinha crianca aqui.^Mira: Eu sei. Vamos andar."};
        if (c == "relogio") return {
            "Mira: Parado as tres e sete. Sempre as tres e sete.^Aren: Ate o tempo desistiu daqui.^Mira: Anota: tres e sete.",
            "Mira: O pendulo balanca, mas os ponteiros nao andam.^Aren: Isso e mais estranho que um fantasma, Mi.^Mira: Concordo."};
        if (c == "retrato") return {
            "Mira: Um retrato de olhos vermelhos. Eles seguem a gente.^Aren: Eu ando de lado e ele nao me perde.^Mira: Para de testar, Ren.",
            "Mira: Essa mulher sorri como se tivesse posado agora ha pouco.^Aren: Entao vira de costas. Nao gosto do jeito que ela olha.",
            "Mira: Uma moldura vazia. A parede foi pintada ao redor.^Aren: Alguem tirou o retrato com pressa. Ou com medo."};
        if (c == "janela") return {
            "Aren: A lua entra pela janela. La fora, a vila dorme.^Mira: Queria dormir assim.^Aren: Depois. Eu guardo seu lugar na fila.",
            "Mira: Pelo vidro vejo o portao do cemiterio. Uma luz fraca brilha la.^Aren: Entao e pra la que a gente vai.^Mira: E pra la que a gente vai."};
        if (c == "grade") return {
            "Mira: Uma janela gradeada. Do outro lado, so escuridao.^Aren: Nao olha muito. Escuridao olha de volta.^Mira: Isso e de livro?^Aren: E da minha cabeca. Pior ainda.",
            "Mira: As grades foram arranhadas por dentro.^Aren: Eu vou fingir que sao marcas de gato."};
        if (c == "arvore") return {
            "Mira: Uma arvore seca. Um corvo nos observa dos galhos.^Aren: Ele me julgou. Senti o olhar.^Mira: Voce se julga sozinho, nao precisa de corvo.",
            "Mira: Marcas de corda no galho mais forte.^Aren: ...Vamos pra outro lugar. Qualquer outro."};
        if (c == "cama") return {
            "Mira: Lencois frios, esticados. Ninguem dorme aqui ha muito tempo.^Aren: Ou dormiu e nao acordou.^Mira: Ren.^Aren: Eu sei, eu sei."};
        if (c == "bau") return {
            "Aren: Trancado. Nem a ferrugem cedeu.^Mira: Se fosse para abrir, a chave estaria por perto.^Aren: Anotado: procurar chave."};
        if (c == "vaso") return {
            "Mira: Um vaso rachado, cheio de poeira cinza.^Aren: Antes tinha flor. Da pra ver o anel da agua.",
            "Aren: Nao tem nada dentro. Eu olhei. Duas vezes.^Mira: E um vaso, Ren."};
        if (c == "planta") return {
            "Mira: Uma planta viva. Aqui, no meio disso tudo.^Aren: Entao alguem ainda rega. Ou ela e teimosa.^Mira: Gosto dela."};
        if (c == "tocha") return {
            "Aren: A chama nao falha. Nem oleo tem.^Mira: Nao encosta nela.^Aren: Estou a um metro, Mi."};
        if (c == "estandarte") return {
            "Mira: Um estandarte desbotado, com um simbolo que nao conheco.^Aren: Parece o brasao de uma familia que nao existe mais."};
        if (c == "vela") return {
            "Mira: A cera derreteu em camadas, uma noite por camada.^Aren: Alguem velou aqui por muito tempo."};
        if (c == "boneca") return {
            "Mira: Um pergaminho enrolado, preso por um fio.^Aren: Nao abre. Meu instinto diz que nao abre.^Mira: O seu instinto so serve pra correr."};
        { auto t = textosCap2(c); if (!t.empty()) return t; }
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
        { const std::string cena = game().scene().name(); noCap2 = cena == "vila2" || cena == "mina" || cena.rfind("mansao_bd", 0) == 0; }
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
        const auto textos = textosDe(chave, noCap2);
        for (const auto& f : dupla::dividir(textos[static_cast<size_t>(std::max(1, n) - 1) % textos.size()]))
            say(f.quem, f.texto);
        int& visto = value(id);
        if (!visto) { visto = 1; value("stat_exame") += 1; }
        if (chave == "resto")
        {
            value("resto_" + std::to_string(n)) = 1;
            if (value("resto_1") && value("resto_2") && value("resto_3") && !value("resto_total"))
            {
                value("resto_total") = 1;
                say("Mira", "O lenco azul. O menino disse que a mae dele nunca saia sem ele.");
                say("Aren", "Eram so tres pedacos, Mi. Foram juntados de proposito, para alguem achar.");
                say("Mira", "Foi um ritual. O mesmo circulo da mansao. Ela viu o que nao devia.");
                say("Aren", "O Thomas nao pode saber. Ele e uma crianca. Nem eu sei como a gente diria isso.");
                say("Mira", "Entao a gente nao diz. Ainda nao.");
            }
        }
    }
};

EASYRPG_SCRIPT(Examinar)
