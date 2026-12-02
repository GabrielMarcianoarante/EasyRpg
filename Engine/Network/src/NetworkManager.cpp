#include "EasyRPG/NetworkManager.hpp"

#include <enet/enet.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#endif

#include <algorithm>
#include <chrono>

namespace easyrpg::net
{
namespace
{
constexpr std::size_t kChannels = 2; // 0 = confiavel, 1 = estado (nao confiavel)
int                   g_enetUsers = 0;
} // namespace

struct NetworkManager::Impl
{
    Role                  role = Role::None;
    ENetHost*             host = nullptr;
    std::vector<ENetPeer*> slots; // indice = PeerId
    NetworkConfig         config;
    std::string           error;
    ENetPeer*             connecting = nullptr; ///< Client ainda tentando entrar
    std::chrono::steady_clock::time_point connectStart;

    void reset()
    {
        if (host)
        {
            for (ENetPeer* p : slots)
                if (p)
                    enet_peer_disconnect_now(p, 0);
            enet_host_flush(host);
            enet_host_destroy(host);
        }
        host = nullptr;
        connecting = nullptr;
        slots.clear();
        role = Role::None;
    }
};

NetworkManager::NetworkManager() : m_impl(std::make_unique<Impl>())
{
    if (g_enetUsers++ == 0 && enet_initialize() != 0)
        m_impl->error = "Nao foi possivel iniciar a rede.";
}

NetworkManager::~NetworkManager()
{
    m_impl->reset();
    if (--g_enetUsers == 0)
        enet_deinitialize();
}

NetworkManager::Role NetworkManager::role() const { return m_impl->role; }
const std::string&   NetworkManager::error() const { return m_impl->error; }

bool NetworkManager::startHost(const NetworkConfig& config)
{
    stop();
    m_impl->error.clear();
    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = config.port;
    const std::size_t peers = config.maxPlayers > 1 ? config.maxPlayers - 1u : 1u;
    m_impl->host = enet_host_create(&address, peers, kChannels, 0, 0);
    if (!m_impl->host)
    {
        m_impl->error = "Nao consegui abrir a porta " + std::to_string(config.port) + ". Ela ja esta em uso?";
        return false;
    }
    m_impl->config = config;
    m_impl->role = Role::Host;
    m_impl->slots.assign(peers + 1, nullptr);
    return true;
}

bool NetworkManager::startClient(const std::string& addressText, const NetworkConfig& config)
{
    stop();
    m_impl->error.clear();
    ENetAddress address;
    if (enet_address_set_host(&address, addressText.c_str()) != 0)
    {
        m_impl->error = "Endereco invalido: " + addressText;
        return false;
    }
    address.port = config.port;
    m_impl->host = enet_host_create(nullptr, 1, kChannels, 0, 0);
    ENetPeer* peer = m_impl->host ? enet_host_connect(m_impl->host, &address, kChannels, 0) : nullptr;
    if (!peer)
    {
        m_impl->reset();
        m_impl->error = "Nao consegui iniciar a conexao.";
        return false;
    }
    enet_peer_timeout(peer, 32, 3000, config.connectTimeoutMs); // falha rapido se o Host nao responder
    m_impl->config = config;
    m_impl->role = Role::Client;
    m_impl->slots.assign(1, nullptr);
    m_impl->connecting = peer;
    m_impl->connectStart = std::chrono::steady_clock::now();
    return true;
}

void NetworkManager::stop() { m_impl->reset(); }

void NetworkManager::poll(std::vector<NetEvent>& out)
{
    Impl& d = *m_impl;
    if (!d.host)
        return;
    ENetEvent ev;
    while (enet_host_service(d.host, &ev, 0) > 0)
    {
        switch (ev.type)
        {
            case ENET_EVENT_TYPE_CONNECT:
            {
                PeerId id = 0;
                if (d.role == Role::Host)
                {
                    std::size_t i = 1;
                    while (i < d.slots.size() && d.slots[i])
                        ++i;
                    if (i >= d.slots.size())
                    {
                        enet_peer_disconnect_now(ev.peer, 0); // lotado
                        break;
                    }
                    id = static_cast<PeerId>(i);
                }
                ev.peer->data = reinterpret_cast<void*>(static_cast<std::uintptr_t>(id) + 1u);
                d.slots[id] = ev.peer;
                if (ev.peer == d.connecting)
                    d.connecting = nullptr;
                enet_peer_timeout(ev.peer, 32, 5000, 10000); // detecta queda em ~10 s
                out.push_back({NetEvent::Type::Connected, id, {}});
                break;
            }
            case ENET_EVENT_TYPE_DISCONNECT:
            {
                const auto tag = reinterpret_cast<std::uintptr_t>(ev.peer->data);
                if (tag == 0 && d.role == Role::Host)
                    break; // conexao recusada (sala cheia): nunca chegou a existir
                const PeerId id = tag == 0 ? 0 : static_cast<PeerId>(tag - 1u);
                if (ev.peer == d.connecting)
                    d.connecting = nullptr;
                if (id < d.slots.size() && d.slots[id] == ev.peer)
                    d.slots[id] = nullptr;
                ev.peer->data = nullptr;
                out.push_back({NetEvent::Type::Disconnected, id, {}});
                break;
            }
            case ENET_EVENT_TYPE_RECEIVE:
            {
                const auto tag = reinterpret_cast<std::uintptr_t>(ev.peer->data);
                if (tag != 0)
                {
                    NetEvent e;
                    e.type = NetEvent::Type::Received;
                    e.peer = static_cast<PeerId>(tag - 1u);
                    e.data.assign(ev.packet->data, ev.packet->data + ev.packet->dataLength);
                    out.push_back(std::move(e));
                }
                enet_packet_destroy(ev.packet);
                break;
            }
            default: break;
        }
    }
    // O ENet so confere o timeout nas retransmissoes (~7 s); aqui o prazo e exato.
    if (d.role == Role::Client && d.connecting)
    {
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - d.connectStart).count();
        if (ms >= static_cast<long long>(d.config.connectTimeoutMs))
        {
            enet_peer_reset(d.connecting);
            d.connecting = nullptr;
            out.push_back({NetEvent::Type::Disconnected, 0, {}});
        }
    }
}

void NetworkManager::send(PeerId to, const std::vector<std::uint8_t>& data, bool reliable)
{
    Impl& d = *m_impl;
    if (!d.host || to >= d.slots.size() || !d.slots[to] || data.empty())
        return;
    ENetPacket* packet = enet_packet_create(data.data(), data.size(), reliable ? static_cast<enet_uint32>(ENET_PACKET_FLAG_RELIABLE) : 0u);
    if (!packet)
        return;
    if (enet_peer_send(d.slots[to], reliable ? 0 : 1, packet) < 0)
        enet_packet_destroy(packet);
}

void NetworkManager::broadcast(const std::vector<std::uint8_t>& data, bool reliable, PeerId except)
{
    for (std::size_t i = 0; i < m_impl->slots.size(); ++i)
        if (i != except && m_impl->slots[i])
            send(static_cast<PeerId>(i), data, reliable);
}

void NetworkManager::flush()
{
    if (m_impl->host)
        enet_host_flush(m_impl->host);
}

int NetworkManager::connectedCount() const
{
    return static_cast<int>(std::count_if(m_impl->slots.begin(), m_impl->slots.end(), [](ENetPeer* p) { return p != nullptr; }));
}

std::vector<std::string> NetworkManager::localAddresses()
{
    std::vector<std::string> found;
    auto add = [&found](const in_addr& a) {
        char text[INET_ADDRSTRLEN] = {};
        if (!inet_ntop(AF_INET, &a, text, sizeof text))
            return;
        const std::string s = text;
        if (s.rfind("127.", 0) == 0 || s.rfind("169.254.", 0) == 0 || s == "0.0.0.0")
            return;
        if (std::find(found.begin(), found.end(), s) == found.end())
            found.push_back(s);
    };
#ifdef _WIN32
    char name[256] = {};
    if (gethostname(name, sizeof name) == 0)
    {
        addrinfo hints{};
        hints.ai_family = AF_INET;
        addrinfo* list = nullptr;
        if (getaddrinfo(name, nullptr, &hints, &list) == 0)
        {
            for (addrinfo* p = list; p; p = p->ai_next)
                add(reinterpret_cast<sockaddr_in*>(p->ai_addr)->sin_addr);
            freeaddrinfo(list);
        }
    }
#else
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) == 0)
    {
        for (ifaddrs* p = list; p; p = p->ifa_next)
            if (p->ifa_addr && p->ifa_addr->sa_family == AF_INET)
                add(reinterpret_cast<sockaddr_in*>(p->ifa_addr)->sin_addr);
        freeifaddrs(list);
    }
#endif
    // VPNs de jogo (Radmin = 26.x, Hamachi = 25.x) primeiro: e o IP que o parceiro vai digitar.
    std::stable_partition(found.begin(), found.end(), [](const std::string& s) { return s.rfind("26.", 0) == 0 || s.rfind("25.", 0) == 0; });
    return found;
}
} // namespace easyrpg::net
