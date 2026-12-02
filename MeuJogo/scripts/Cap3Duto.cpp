// LUTA DO OCULTISTA (cap. 3, cena "mina"). Entidade "ocultista_mina". Fluxo: com a Carta do Eliseu na mochila, ele sai do
// escuro e PERSEGUE o jogador; ao alcancar (ou apos 30 s) comeca a luta POR TURNOS.
//   SOLO: so o Aren luta (inimigo 40 de vida).  DUPLA (multiplayer): Aren e Mira alternam turnos (inimigo 70 de vida).
// Sincronia: cada acao vira uma mensagem (netSend pre + "*") que os dois jogos aplicam; so o Host decide o ataque do inimigo.
// Ajuste o equilibrio nas constantes. Sem acentos (a fonte nao tem).
#include <EasyRPG.hpp>
#include "Dupla.hpp"

namespace
{
using NetMsg = easyrpg::Game::NetMsg;

class Cap3Duto : public easyrpg::Script
{
    static constexpr int   kHpJogador = 30;
    int kHpSolo = 40, kHpDupla = 70, idx = 1;
    std::string pre, flag;
    static constexpr float kVel = 48.f, kPego = 14.f, kTempoMax = 30.f;
    const char* nomes[2] = {"Aren", "Mira"};

    enum class E { Off, Espera, Chase, Luta, Fim };
    E     estado = E::Off;
    float t = 0.f, pausaInimigo = 0.f;
    bool  perguntando = false;
    int   n = 1, meu = 0, turno = 0, hp[2] = {kHpJogador, kHpJogador}, eHp = kHpSolo, eMax = kHpSolo, golpes = 0;

    void onStart() override
    {
        const std::string nome = self.entity().name();
        idx = std::atoi(nome.c_str() + nome.find_last_of('_') + 1);
        pre = "duto" + std::to_string(idx) + "_";
        flag = "duto_d" + std::to_string(idx);
        kHpSolo = idx == 1 ? 32 : (idx == 2 ? 44 : 66);
        kHpDupla = kHpSolo + 30;
        self.setSolid(false);
        estado = value(flag) ? E::Fim : E::Espera;
        if (estado == E::Fim) { self.setVisible(false); self.setPosition(-300.f, -300.f); }
        else home = self.position();
    }
    Vec2 home{};
    bool liberado() { return idx < 3 || value("duto_boss_eu") != 0; } // o mestre so ataca depois da cena dele

    Vec2 jogador() { const Sprite p = find("player"); return p ? p.position() : Vec2{472.f, 600.f}; }

    void onUpdate(float dt) override
    {
        NetMsg m;
        while (netTake(m, pre)) receber(m);
        t += dt;
        if (estado == E::Fim && !value("cap3_luta") && inventory().has("CartaEliseu")) { estado = E::Espera; t = 0.f; }
        if (estado == E::Espera && liberado() && !dialogueOpen() && !gamePaused())
        {
            const Vec2 p = jogador(), a = self.position();
            if (std::hypot(p.x - a.x, p.y - a.y) < 120.f)
            {
                playSound("blip.wav", 100.f, 0.4f);
                message(idx == 3 ? "O Mestre do Circulo levanta o capuz." : "Um ocultista guarda o duto. Ele viu voces!", 3.f);
                estado = E::Chase; t = 0.f;
            }
        }
        else if (estado == E::Chase)
        {
            const Vec2 p = jogador(), a = self.position();
            const float dx = p.x - a.x, dy = p.y - a.y, d = std::sqrt(dx * dx + dy * dy);
            self.setLayer(10 + static_cast<int>(a.y) + 24);
            if (d < kPego || t > 12.f) { netSend(pre + "ini"); iniciar(); }
            else if (!gamePaused()) self.setPosition(a.x + dx / d * kVel * dt, a.y + dy / d * kVel * dt);
        }
        else if (estado == E::Luta)
            turnos(dt);
    }

    // ---------------------------------------------------------------- luta
    void iniciar()
    {
        if (estado == E::Luta || estado == E::Fim) return;
        estado = E::Luta;
        n = online() ? 2 : 1;
        meu = (online() && !souHost()) ? 1 : 0;
        hp[0] = hp[1] = kHpJogador;
        eMax = eHp = (n == 2 ? kHpDupla : kHpSolo);
        turno = 0; golpes = 0; perguntando = false; pausaInimigo = 0.f;
        value("cutscene") = 1;
        const Vec2 p = jogador();
        self.setPosition(p.x, p.y - 40.f);
        playSound("blip.wav", 100.f, 0.5f);
        say(idx == 3 ? "Mestre do Circulo" : "Ocultista", idx == 1 ? "Mais dois ratos nos dutos. O padre vai gostar de saber." : (idx == 2 ? "Voces passaram pelas brasas. Nao passam por mim." : "Eu abri esta porta por vinte anos. Voces nao vao fecha-la."));
        for (const auto& f : dupla::dividir(n == 2 ? "Aren: Ele nao vai levar nada.^Mira: Em dupla, Ren. Eu te cubro." : "Aren: Vem, entao. Eu nao tenho mais medo do escuro."))
            say(f.quem, f.texto);
        tela("Vez de " + std::string(nomes[0]));
    }

    void turnos(float dt)
    {
        if (dialogueOpen()) return;
        if (perguntando)
        {
            const int r = takeAnswer();
            if (r < 0) return;
            perguntando = false;
            if (r == 0) agir(pre + "atk", randomInt(5, 9));
            else if (r == 1) agir(pre + "atk", chance(0.6f) ? randomInt(10, 15) : 0);
            else agir(pre + "cura", randomInt(8, 12));
        }
        else if (turno == meu)
        {
            perguntando = true;
            ask("Sua vez, " + std::string(nomes[meu]) + "!", {"Atacar", "Golpe Forte (pode errar)", "Curar"});
        }
        else if (turno == n && (!online() || souHost()))
        {
            pausaInimigo += dt;
            if (pausaInimigo < 1.4f) return;
            pausaInimigo = 0.f;
            int alvo = 0;
            if (n == 2) alvo = hp[0] <= 0 ? 1 : (hp[1] <= 0 ? 0 : randomInt(0, 1));
            const bool forte = (++golpes % 3 == 0);
            agir(pre + "ene", chance(0.15f) ? 0 : (forte ? randomInt(8, 11) : randomInt(3, 7)), alvo);
        }
    }

    void agir(const std::string& tipo, int a, int b = -1)
    {
        if (b < 0) b = meu;
        netSend(tipo, a, b);
        aplicar(tipo, a, b);
    }

    void receber(const NetMsg& m)
    {
        if (m.key == pre + "ini") iniciar();
        else if (estado == E::Luta) aplicar(m.key, m.a, m.b);
    }

    // Aplicado igualzinho nos dois jogos.
    void aplicar(const std::string& tipo, int a, int b)
    {
        b = std::clamp(b, 0, 1);
        std::string log;
        if (tipo == pre + "atk")
        {
            eHp = std::max(0, eHp - a);
            log = a > 0 ? std::string(nomes[b]) + " causou " + std::to_string(a) + " de dano!" : std::string(nomes[b]) + " errou o golpe!";
        }
        else if (tipo == pre + "cura") { hp[b] = std::min(kHpJogador, hp[b] + a); log = std::string(nomes[b]) + " recuperou " + std::to_string(a) + " de vida."; }
        else if (tipo == pre + "ene")
        {
            hp[b] = std::max(0, hp[b] - a);
            log = a == 0 ? "O ocultista errou!" : (a >= 8 ? "RAJADA ESCARLATE em " : "O ocultista acerta ") + std::string(nomes[b]) + ": -" + std::to_string(a);
        }
        else return;
        playSound("blip.wav", 80.f, tipo == pre + "ene" ? 0.6f : 1.1f);
        if (eHp <= 0) return vencer();
        if (n == 1 ? hp[0] <= 0 : (hp[0] <= 0 && hp[1] <= 0)) return derrota();
        do turno = (turno + 1) % (n + 1); while (turno < n && hp[turno] <= 0);
        tela(log + "  |  " + (turno == n ? "Vez do ocultista" : "Vez de " + std::string(nomes[turno])));
    }

    void tela(const std::string& log)
    {
        for (int i = 0; i < n; ++i)
        {
            const float y = 8.f + 34.f * static_cast<float>(i);
            showText(std::string("lh") + std::to_string(i), std::string(nomes[i]) + " " + std::to_string(hp[i]) + "/" + std::to_string(kHpJogador), 8.f, y);
            showBar(std::string("lb") + std::to_string(i), 8.f, y + 16.f, 100.f, static_cast<float>(hp[i]) / kHpJogador, {90, 170, 255, 255});
        }
        const float y = 8.f + 34.f * static_cast<float>(n);
        showText("lhe", "Ocultista " + std::to_string(eHp) + "/" + std::to_string(eMax), 8.f, y);
        showBar("lbe", 8.f, y + 16.f, 100.f, static_cast<float>(eHp) / eMax, {220, 70, 70, 255});
        showText("llog", log, 8.f, y + 36.f);
    }

    void derrota()
    {
        hp[0] = hp[1] = kHpJogador; eHp = eMax; turno = 0; perguntando = false;
        say("Ocultista", "Ja cairam? Levantem. O padre quer voces inteiros.");
        for (const auto& f : dupla::dividir("Mira: Ele esta brincando com a gente.^Aren: Entao a gente levanta e acaba com a brincadeira."))
            say(f.quem, f.texto);
        tela("Vez de " + std::string(nomes[0]));
    }

    void vencer()
    {
        estado = E::Fim;
        clearHud();
        value(flag) = 1;
        value("cutscene") = 0;
        playSound("blip.wav", 100.f, 1.4f);
        say(idx == 3 ? "Mestre do Circulo" : "Ocultista", idx == 3 ? "Entao e isso... Ele sabia que viriam. Subam. O padre espera no altar, e ele ja sabe os nomes de voces." : "Chega. Sigam o duto. O padre gosta de quem chega longe.");
        say("O inimigo cai e desaparece entre as sombras do duto, deixando so um cheiro de cera queimada.");
        static const char* fim[] = {"", "Aren: Um. Falta saber quantos tem.^Mira: Nao conte. Ande.", "Mira: Ele cedeu rapido demais, Ren.^Aren: Ou nos quer la dentro. Ando mesmo assim.", "Mira: Acabou?^Aren: Nao. Ele disse padre. Altar. E a porta la em cima ja esta abrindo."};
        for (const auto& f : dupla::dividir(fim[std::clamp(idx, 1, 3)]))
            say(f.quem, f.texto);
        self.setVisible(false);
        self.setPosition(-300.f, -300.f);
        
    }
};
} // namespace

EASYRPG_SCRIPT(Cap3Duto)
