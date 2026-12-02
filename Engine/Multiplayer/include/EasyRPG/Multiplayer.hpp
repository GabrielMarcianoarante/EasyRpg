#pragma once

// Cooperativo em LAN/VPN (Listen Server): sala (lobby) + sincronizacao dos jogadores.
// Usa a camada de rede (NetworkManager) e so toca no jogo pela API publica da engine.
#include "EasyRPG/NetworkManager.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace easyrpg
{
class Game;

class Multiplayer
{
public:
    enum class Phase
    {
        Off,        ///< Jogando sozinho.
        Hosting,    ///< Sala aberta, esperando o parceiro.
        Connecting, ///< Client tentando entrar.
        Playing,    ///< Partida em dupla em andamento.
        Failed      ///< Falhou; status() explica.
    };

    /// Cria a sala (Host). Quando o parceiro entra, a partida comeca sozinha.
    bool host(std::uint16_t port = 7777);
    /// Entra na sala de um Host.
    bool join(const std::string& address, std::uint16_t port = 7777);
    /// Fecha a rede e volta a jogar sozinho.
    void cancel();

    Phase                    phase() const { return m_phase; }
    bool                     active() const { return m_phase == Phase::Playing; }
    bool                     isHost() const { return m_net.role() == net::NetworkManager::Role::Host; }
    const std::string&       status() const { return m_status; }
    std::uint16_t            port() const { return m_config.port; }
    std::vector<std::string> localAddresses() const { return net::NetworkManager::localAddresses(); }
    /// true uma unica vez quando a partida em dupla acaba de comecar (Host e Client): a tela de inicio muda de cena.
    bool takeStart()
    {
        const bool s = m_startFlag;
        m_startFlag = false;
        return s;
    }

    /// Porteiro da troca de cena. true = pode trocar agora (jogando sozinho, ou parceiro fora de mapa).
    /// false = pedido enviado; a troca so sai quando o parceiro pedir a MESMA cena (takeSceneGo()).
    bool gateScene(Game& game, const std::string& scene, const std::string& entrance);
    struct SceneGo
    {
        std::string scene, entrance;
    };
    /// Libera uma unica vez a troca combinada (ja sincroniza o sorteio). Chame todo quadro.
    bool takeSceneGo(SceneGo& out);

    /// Uma vez por quadro (em qualquer cena, inclusive pausado): rede + sincronizacao.
    void update(Game& game, float dt);

private:
    struct State // o que os outros precisam ver de um jogador
    {
        std::string  scene, texture;
        float        x = 0.f, y = 0.f, sx = 1.f, sy = 1.f;
        std::int32_t layer = 0, frame = 0, cols = 1, rows = 1;
        bool         visible = true;
    };
    struct Remote
    {
        State state;
        bool  seen = false; ///< ja recebeu ao menos um estado
        float shownX = 0.f, shownY = 0.f;
        bool  placed = false; ///< shownX/Y valem (evita "deslizar" do canto ao aparecer)
    };

    void handle(Game& game, const net::NetEvent& ev);
    void sendLocal(Game& game);
    void syncInventory(Game& game); ///< envia o que o jogador local pegou/usou e mostra o aviso
    static std::string displayName(const std::string& item);
    static const char* characterName(std::uint8_t id);
    void applyRemotes(Game& game, float dt);
    static std::vector<std::uint8_t> encode(std::uint8_t id, const State& s);
    void fail(const std::string& message);
    void forgetRemotes();
    void tryResolveScene();
    bool partnerInMap() const;
    std::string partnerScene() const; ///< cena do parceiro ("" = nenhuma)
    std::string m_here;               ///< cena local (atualizada todo quadro)
    float       m_reqX = 0.f, m_reqY = 0.f, m_remind = 0.f; ///< onde o jogador pediu a troca / lembrete de espera
    static bool together(const std::string& from, const std::string& to); ///< troca de capitulo: os dois juntos

    struct SceneReq
    {
        std::string scene, entrance;
        float       left = 0.f; ///< segundos ate desistir; <= 0 = sem pedido
    };
    SceneReq m_localReq, m_remoteReq;
    bool     m_goReady = false;
    SceneGo  m_go;
    std::uint32_t m_seed = 0;

    net::NetworkManager m_net;
    net::NetworkConfig  m_config;
    Phase               m_phase = Phase::Off;
    std::string         m_status;
    bool                m_startFlag = false;
    std::uint8_t        m_myId = 0;
    float               m_sendAccum = 0.f;
    std::map<std::uint8_t, Remote> m_remotes;
    std::vector<net::NetEvent>     m_events;
};

/// Instancia unica do jogo.
Multiplayer& multiplayer();
} // namespace easyrpg
