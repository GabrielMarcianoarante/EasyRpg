// PUBLICO: o Ocultista (todo de preto, olhos vermelhos). Ninguem sabe quem e. Tres scripts:
//   OcultistaPerseguidor : cena "vila2". Na estrada ele aparece atras do jogador (susto) e persegue ate o portao da mansao.
//                          Se te alcanca: outro susto e voce volta ao ponto onde ele apareceu (sem game over).
//   OcultistaPortao      : cena "mansao_bd". Ele reaparece parado no portao, olha e some (so uma vez).
//   FugaInterior         : cena "mansao_bd_interior". Ao entrar pela primeira vez: a porta bate, ele aparece e o jogador
//                          corre pelo corredor reto (o salao) ate as luzes apagarem. Depois comecam as quests da mansao.
// Valores: fuga (1 = correndo, Jogador fica mais rapido), cutscene (1 = Jogador parado), ocu_visto, ocu_fim, ocu_chegou, fuga_int (0,1,2).
#include <EasyRPG.hpp>
#include "Dupla.hpp"
#include "Susto.hpp"

namespace
{
constexpr easyrpg::UiColor kVermelho{255, 70, 70, 255};
std::uint8_t alfa(float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f); }

class OcultistaPerseguidor : public ComSusto
{
    enum class Estado { Dormindo, Ruido, Susto, Cacando, Pego, Fim };
    // Ele so aparece depois de ler os 6 papeis da estrada: barulho no mato (2,8 s) e entao o susto.
    static bool leuTudo(OcultistaPerseguidor& o) { for (int n : {13, 14, 16, 17, 19, 20}) if (!o.value("papel_" + std::to_string(n))) return false; return true; }
    int ruidos = 0;
    static constexpr float kFimY = 190.f;     // perto do portao da propriedade: acaba
    static constexpr float kVel = 66.f, kAtras = 150.f, kLonge = 240.f, kPego = 12.f;

    Estado estado = Estado::Dormindo;
    Sprite aura;
    Vec2   pos{}, inicio{};
    float  tempo = 0.f, batida = 0.f, dist = 999.f;

    void mostrar(bool v) { self.entity().setVisible(v); if (aura) aura.setVisible(v); }
    void atrasDe(const Vec2& p) { pos = {p.x - 4.f, p.y + kAtras}; self.setPosition(pos); }
    void sortear() { self.setLayer(10 + static_cast<int>(pos.y) + 24); if (aura) { aura.setPosition(pos.x - 24.f, pos.y - 8.f); aura.setLayer(10 + static_cast<int>(pos.y) + 23); } }

    void onStart() override
    {
        aura = find("aura_ocultista");
        if (!aura) aura = spawn("aura_ocultista", "brilho_vermelho.png", -300.f, -300.f);
        mostrar(false);
        if (value("ocu_fim")) { estado = Estado::Fim; return; }
        if (value("ocu_visto")) // jogo carregado no meio da perseguicao
        {
            const Sprite p = find("player");
            if (p) { inicio = p.position(); atrasDe(inicio); mostrar(true); estado = Estado::Cacando; value("fuga") = 1; aviso(); }
        }
    }
    void aviso() { showText("fuga", "CORRA! Chegue a mansao!", 8.f, 24.f, kVermelho); }

    void terminar()
    {
        estado = Estado::Fim;
        value("ocu_fim") = 1; value("ocu_chegou") = 1; value("fuga") = 0;
        hideText("fuga");
        mostrar(false);
    }

    void aoFimSusto() override
    {
        const Sprite p = find("player");
        if (estado == Estado::Susto) { estado = Estado::Cacando; aviso(); }
        else if (estado == Estado::Pego && p)
        {
            Sprite q = find("player");
            q.setPosition(inicio);
            atrasDe(inicio);
            estado = Estado::Cacando;
            message("Tudo escurece... e voce esta de volta na estrada. CORRA!", 3.f);
        }
    }

    void onUpdate(float dt) override
    {
        if (estado == Estado::Fim || estado == Estado::Susto || estado == Estado::Pego) return;
        const Sprite p = find("player");
        if (!p) return;
        const Vec2 pp = p.position();
        if (estado == Estado::Dormindo)
        {
            if (value("ocu_visto") || dialogueOpen() || !leuTudo(*this)) return;
            estado = Estado::Ruido; tempo = 0.f; ruidos = 0;
            message("Algo se mexe no mato, bem atras de voces...", 3.f);
            return;
        }
        if (estado == Estado::Ruido)
        {
            tempo += dt;
            static const float marcas[] = {0.2f, 1.0f, 1.7f, 2.3f};
            if (ruidos < 4 && tempo >= marcas[ruidos]) { playSound("blip.wav", 70.f + 8.f * static_cast<float>(ruidos), 0.3f + 0.05f * static_cast<float>(ruidos)); ++ruidos; }
            if (tempo >= 2.8f)
            {
                value("ocu_visto") = 1; value("fuga") = 1;
                inicio = pp; atrasDe(pp); sortear(); mostrar(true);
                estado = Estado::Susto;
                susto(1.5f, true, 100.f, false); // cada jogo dispara o seu: nao espelha (senao vinha 2x)
            }
            return;
        }
        if (pp.y < kFimY) { terminar(); return; }
        tempo += dt;
        dist = std::hypot(pp.x - pos.x, pp.y - pos.y); // distancia ate MIM (susto, pego, tela vermelha)
        // Dupla: ele persegue quem estiver mais perto (eu ou o parceiro). Os dois jogos veem as mesmas posicoes.
        Vec2  alvo = pp;
        float dAlvo = dist;
        for (int id = 0; id < 4; ++id)
        {
            const Sprite g = find("parceiro_" + std::to_string(id));
            if (!g) continue;
            const float d = std::hypot(g.position().x - pos.x, g.position().y - pos.y);
            if (d < dAlvo) { dAlvo = d; alvo = g.position(); }
        }
        float dx = alvo.x - pos.x, dy = alvo.y - pos.y;
        const float dc = std::max(dAlvo, 0.001f);
        if (dAlvo > kLonge) // ficou para tras: reaparece logo atras
        {
            pos = {alvo.x + (-dx / dc) * kAtras, alvo.y + (-dy / dc) * kAtras};
            dx = alvo.x - pos.x; dy = alvo.y - pos.y; dAlvo = std::hypot(dx, dy);
        }
        if (dAlvo > 0.1f) { pos.x += dx / dAlvo * kVel * dt; pos.y += dy / dAlvo * kVel * dt; }
        dist = std::hypot(pp.x - pos.x, pp.y - pos.y);
        self.setPosition(pos.x, pos.y + std::sin(tempo * 9.f) * 1.5f);
        sortear();
        mostrar(std::fmod(tempo, 1.9f) < 1.82f); // pisca de leve
        batida -= dt;
        if (batida <= 0.f) { playSound("coracao.wav", std::clamp(110.f - dist * 0.4f, 35.f, 100.f), 1.f); batida = std::clamp(dist / 200.f, 0.38f, 1.f); }
        if (dist < kPego) { estado = Estado::Pego; mostrar(true); susto(2.0f); }
    }

    void onUI(float dt) override
    {
        if (estado == Estado::Cacando && dist < 190.f)
        {
            const Vec2 s = screenSize();
            drawRect(0, 0, s.x, s.y, {120, 0, 0, alfa((1.f - dist / 190.f) * 0.3f)});
        }
        desenharSusto(dt);
    }
};

class OcultistaPortao : public ComSusto
{
    enum class E { Espera, Vendo, Fim };
    E     e = E::Espera;
    float t = 0.f;

    void onStart() override
    {
        self.entity().setVisible(false);
        if (!value("ocu_chegou") || value("ocu_portao_visto")) e = E::Fim;
    }
    void onUpdate(float dt) override
    {
        if (e == E::Fim || dialogueOpen() || gamePaused()) return;
        t += dt;
        if (e == E::Espera && t > 2.5f)
        {
            self.setLayer(900);
            self.entity().setVisible(true);
            playSound("susto.wav", 35.f, 1.4f);
            e = E::Vendo; t = 0.f;
            say(dupla::kJ2, "Ren... nao vire de uma vez. Tem alguem parado atras de nos, no portao.");
        }
        else if (e == E::Vendo && t > 3.2f)
        {
            self.entity().setVisible(false);
            playSound("blip.wav", 100.f, 0.3f);
            value("ocu_portao_visto") = 1;
            e = E::Fim;
            say(dupla::kJ1, "Sumiu. Isso nao me deixa mais tranquilo, Mi. Deixa mais ainda.");
        }
    }
};

class FugaInterior : public ComSusto
{
    enum class E { Esperando, Porta, Correndo, Escuro, Fim };
    E     e = E::Esperando;
    Sprite oc;
    Vec2  pos{};
    float t = 0.f, escuro = 0.f, flash = 0.f, batida = 0.f, tempo = 0.f;
    bool  sumiu = false;

    void onStart() override {}

    void onUpdate(float dt) override
    {
        if (e == E::Fim) return;
        Sprite p = find("player");
        if (!p) return;
        if (e == E::Esperando)
        {
            if (value("fuga_int") != 1) return;
            value("cutscene") = 1;
            e = E::Porta; t = 0.f; escuro = 1.f;
            playSound("porta_bate.wav", 100.f, 1.f);
            message("A porta bate atras de voces com um estrondo.", 3.5f);
            return;
        }
        t += dt; tempo += dt;
        if (e == E::Porta)
        {
            escuro = std::max(0.f, 1.f - t / 0.9f);
            if (t >= 1.3f)
            {
                pos = {p.position().x - 4.f, p.position().y + 56.f};
                oc = spawn("ocultista_int", "ocultista.png", pos.x, pos.y);
                playSound("susto.wav", 60.f, 1.25f);
                flash = 0.4f; value("fuga") = 1;
                e = E::Correndo;
            }
            return;
        }
        if (e == E::Correndo)
        {
            p.moveAndCollide({0.f, -125.f * dt});
            const Vec2 q = p.position();
            pos.y = std::max(q.y + 34.f, pos.y - 119.f * dt);
            pos.x = q.x - 4.f;
            oc.setPosition(pos.x, pos.y + std::sin(tempo * 10.f) * 1.5f);
            oc.setLayer(10 + static_cast<int>(pos.y) + 24);
            batida -= dt;
            if (batida <= 0.f) { playSound("coracao.wav", 90.f, 1.f); batida = 0.45f; }
            if (q.y <= 330.f) { e = E::Escuro; t = 0.f; playSound("porta_bate.wav", 70.f, 1.6f); }
            return;
        }
        // Escuro: as luzes morrem, ele some, as luzes voltam e a conversa comeca.
        escuro = t < 0.25f ? t / 0.25f : (t < 1.4f ? 1.f : std::max(0.f, 1.f - (t - 1.4f) / 0.7f));
        if (t >= 0.25f && !sumiu) { sumiu = true; if (oc) oc.setVisible(false); }
        if (t >= 2.1f)
        {
            e = E::Fim;
            value("cutscene") = 0; value("fuga") = 0; value("fuga_int") = 2;
            say("Narrador", "Silencio. A figura sumiu, mas o ar ainda esta gelado.");
            say(dupla::kJ2, "Ren... aquilo tinha um capuz e nenhum rosto. E sabia exatamente onde a gente estava.");
            say(dupla::kJ1, "Entao a gente descobre quem e antes dele nos achar de novo. Vamos revistar a casa.");
        }
    }

    void onUI(float dt) override
    {
        const Vec2 s = screenSize();
        if (escuro > 0.f) drawRect(0, 0, s.x, s.y, {0, 0, 0, alfa(escuro)});
        if (flash > 0.f) { flash -= dt; drawRect(0, 0, s.x, s.y, {190, 0, 0, alfa(flash * 1.5f)}); }
        desenharSusto(dt);
    }
};
} // namespace

EASYRPG_SCRIPT(OcultistaPerseguidor)
EASYRPG_SCRIPT(OcultistaPortao)
EASYRPG_SCRIPT(FugaInterior)
