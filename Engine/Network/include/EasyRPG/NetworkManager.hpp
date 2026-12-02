#pragma once

// Camada de rede (ENet/UDP). Nao conhece renderizacao, fisica nem logica do jogo.
// O mesmo objeto atua como Host (Listen Server) ou Client. Nenhum header de ENet aparece aqui.
#include "EasyRPG/NetworkConfig.hpp"
#include "EasyRPG/NetworkPacket.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace easyrpg::net
{
/// 0 = Host. Clients recebem 1, 2, ... Quem e Client so enxerga o peer 0 (o Host).
using PeerId = std::uint8_t;

struct NetEvent
{
    enum class Type { Connected, Disconnected, Received };
    Type                      type = Type::Received;
    PeerId                    peer = 0;
    std::vector<std::uint8_t> data; ///< So em Received.
};

class NetworkManager
{
public:
    enum class Role { None, Host, Client };

    NetworkManager();
    ~NetworkManager();
    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;

    /// Abre a porta UDP e espera jogadores. false = erro (veja error()).
    bool startHost(const NetworkConfig& config);
    /// Comeca a conectar (assincrono): o resultado chega como evento Connected ou Disconnected.
    bool startClient(const std::string& address, const NetworkConfig& config);
    void stop();

    Role               role() const;
    bool               running() const { return role() != Role::None; }
    const std::string& error() const;

    /// Chame uma vez por quadro: acrescenta os eventos em 'out'.
    void poll(std::vector<NetEvent>& out);
    /// reliable = true: chega sempre e em ordem (canal 0). false: pode se perder e so o mais novo vale (canal 1).
    void send(PeerId to, const std::vector<std::uint8_t>& data, bool reliable);
    void sendToHost(const std::vector<std::uint8_t>& data, bool reliable) { send(0, data, reliable); }
    /// Envia a todos os conectados, menos a 'except' (use 255 para nao excluir ninguem).
    void broadcast(const std::vector<std::uint8_t>& data, bool reliable, PeerId except = 255);
    void flush();

    /// Quantos peers estao conectados agora (no Client: 0 ou 1).
    int connectedCount() const;

    /// Enderecos IPv4 desta maquina (sem 127.x); os de VPN (Radmin 26.x) vem primeiro.
    static std::vector<std::string> localAddresses();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
} // namespace easyrpg::net
