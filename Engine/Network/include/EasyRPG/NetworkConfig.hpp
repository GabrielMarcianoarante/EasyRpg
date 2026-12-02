#pragma once

#include <cstdint>

namespace easyrpg::net
{
/// Configuracao da rede. Para mais jogadores no futuro, basta aumentar maxPlayers
/// (o protocolo ja usa um id por jogador; o Host repassa o estado de cada um aos demais).
struct NetworkConfig
{
    std::uint16_t port = 7777;
    std::uint8_t  maxPlayers = 2;         ///< Inclui o Host.
    float         sendRateHz = 20.f;      ///< Atualizacoes de posicao por segundo.
    std::uint32_t connectTimeoutMs = 5000; ///< Tempo maximo para o Client conseguir entrar.
    std::uint32_t protocolVersion = 2;    ///< Host e Client precisam ter o mesmo valor.
};
} // namespace easyrpg::net
