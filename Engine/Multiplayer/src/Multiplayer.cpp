#include "EasyRPG/Multiplayer.hpp"

#include "EasyRPG/Game.hpp"
#include "EasyRPG/Script.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace easyrpg
{
Multiplayer& multiplayer()
{
    static Multiplayer instance;
    return instance;
}

static std::string partnerName(std::uint8_t id) { return "parceiro_" + std::to_string(static_cast<int>(id)); }

bool Multiplayer::host(std::uint16_t port)
{
    cancel();
    m_config.port = port;
    if (!m_net.startHost(m_config))
    {
        fail(m_net.error());
        return false;
    }
    m_myId = 0;
    m_phase = Phase::Hosting;
    m_status = "Sala criada. Aguardando o parceiro...";
    return true;
}

bool Multiplayer::join(const std::string& address, std::uint16_t port)
{
    cancel();
    m_config.port = port;
    if (!m_net.startClient(address, m_config))
    {
        fail(m_net.error());
        return false;
    }
    m_phase = Phase::Connecting;
    m_status = "Conectando em " + address + "...";
    return true;
}

void Multiplayer::forgetRemotes()
{
    for (auto& entry : m_remotes) // os "fantasmas" somem do mapa no proximo update()
        entry.second.seen = false;
}

void Multiplayer::cancel()
{
    m_net.stop();
    forgetRemotes();
    m_phase = Phase::Off;
    m_status.clear();
    m_startFlag = false;
    m_localReq.left = m_remoteReq.left = 0.f;
    m_goReady = false;
}

void Multiplayer::fail(const std::string& message)
{
    m_net.stop();
    forgetRemotes();
    m_phase = Phase::Failed;
    m_status = message;
}

std::vector<std::uint8_t> Multiplayer::encode(std::uint8_t id, const State& s)
{
    net::PacketWriter w(net::PacketType::PlayerState);
    w.u8(id).str(s.scene).str(s.texture).f32(s.x).f32(s.y).f32(s.sx).f32(s.sy);
    w.i32(s.layer).i32(s.frame).i32(s.cols).i32(s.rows).u8(s.visible ? 1 : 0);
    return w.data();
}

void Multiplayer::handle(Game& game, const net::NetEvent& ev)
{
    using net::PacketType;
    switch (ev.type)
    {
        case net::NetEvent::Type::Connected:
            if (!isHost()) // Client: conectou no Host, se apresenta
                m_net.sendToHost(net::PacketWriter(PacketType::Hello).u32(m_config.protocolVersion).data(), true);
            break;

        case net::NetEvent::Type::Disconnected:
            if (isHost())
            {
                m_remotes[ev.peer].seen = false;
                game.showMessage("O parceiro saiu da partida.", 4.f);
            }
            else if (m_phase == Phase::Connecting)
                fail("Nao consegui conectar. Confira o IP, o Radmin e o firewall.");
            else
            {
                cancel();
                game.showMessage("Conexao com o parceiro perdida. Jogando sozinho.", 5.f);
            }
            break;

        case net::NetEvent::Type::Received:
        {
            net::PacketReader r(ev.data);
            switch (r.type())
            {
                case PacketType::Hello: // so o Host recebe
                {
                    if (!isHost())
                        break;
                    if (r.u32() != m_config.protocolVersion || !r.ok())
                    {
                        m_net.send(ev.peer, net::PacketWriter(PacketType::Reject).data(), true);
                        break;
                    }
                    m_net.send(ev.peer, net::PacketWriter(PacketType::Welcome).u8(ev.peer).u8(m_config.maxPlayers).data(), true);
                    m_seed = std::random_device{}();
                    Script::seedRng(m_seed); // os dois sorteiam a mesma sequencia (mesmas falas)
                    m_net.send(ev.peer, net::PacketWriter(PacketType::Start).u32(m_seed).data(), true);
                    if (m_phase == Phase::Hosting)
                    {
                        m_phase = Phase::Playing;
                        m_startFlag = true;
                    }
                    game.showMessage("Parceiro conectado!", 3.f);
                    break;
                }
                case PacketType::Welcome:
                    m_myId = r.u8();
                    break;
                case PacketType::Start: // Client
                    m_seed = r.u32();
                    if (r.ok())
                        Script::seedRng(m_seed);
                    if (m_phase == Phase::Connecting)
                    {
                        m_phase = Phase::Playing;
                        m_startFlag = true;
                    }
                    break;
                case PacketType::SceneReq: // so o Host recebe
                {
                    SceneReq q;
                    q.scene = r.str();
                    q.entrance = r.str();
                    if (!isHost() || !r.ok())
                        break;
                    q.left = q.scene.empty() ? 0.f : 600.f; // cena vazia = o parceiro desistiu do pedido
                    m_remoteReq = q;
                    tryResolveScene();
                    break;
                }
                case PacketType::SceneGo: // so o Client recebe
                {
                    const std::string scene = r.str();
                    const std::uint32_t seed = r.u32();
                    if (isHost() || !r.ok() || m_localReq.left <= 0.f || m_localReq.scene != scene)
                        break; // pedido de outra cena: ignora (o prazo local pode ter acabado: o Host ja decidiu, entao vai junto)
                    m_go = {scene, m_localReq.entrance};
                    m_seed = seed;
                    m_goReady = true;
                    m_localReq.left = 0.f;
                    break;
                }
                case PacketType::Reject:
                    fail("Versao do jogo diferente da do Host. Atualizem os dois.");
                    break;
                case PacketType::PlayerState:
                {
                    std::uint8_t id = r.u8();
                    State        s;
                    s.scene = r.str();
                    s.texture = r.str();
                    s.x = r.f32(); s.y = r.f32(); s.sx = r.f32(); s.sy = r.f32();
                    s.layer = r.i32(); s.frame = r.i32(); s.cols = r.i32(); s.rows = r.i32();
                    s.visible = r.u8() != 0;
                    if (!r.ok())
                        break;
                    if (isHost())
                    {
                        id = ev.peer; // o Host nao confia no id que vem escrito no pacote
                        m_net.broadcast(encode(id, s), false, ev.peer); // repassa aos outros clients
                    }
                    if (id == m_myId)
                        break;
                    Remote& rem = m_remotes[id];
                    if (isHost() && rem.seen && rem.state.scene != s.scene)
                        m_remoteReq.left = 0.f; // o parceiro saiu da porta (foi para outra cena): pedido cancelado
                    rem.state = s;
                    rem.seen = true;
                    break;
                }
                case PacketType::ScriptMsg:
                {
                    std::uint8_t id = r.u8();
                    const std::string key = r.str();
                    const std::int32_t a = r.i32(), b = r.i32();
                    if (!r.ok())
                        break;
                    if (isHost())
                    {
                        id = ev.peer;
                        m_net.broadcast(net::PacketWriter(PacketType::ScriptMsg).u8(id).str(key).i32(a).i32(b).data(), true, ev.peer);
                    }
                    if (id != m_myId)
                        game.pushNetIn({key, a, b, id});
                    break;
                }
                case PacketType::InventoryOp:
                {
                    std::uint8_t id = r.u8();
                    const std::string name = r.str(), icon = r.str();
                    const std::int32_t amount = r.i32();
                    if (!r.ok() || name.empty() || amount == 0)
                        break;
                    if (isHost())
                    {
                        id = ev.peer;
                        m_net.broadcast(net::PacketWriter(PacketType::InventoryOp).u8(id).str(name).str(icon).i32(amount).data(), true, ev.peer);
                    }
                    if (id == m_myId)
                        break;
                    if (amount > 0)
                    {
                        game.inventory().addQuiet(name, amount, icon);
                        game.showToast(std::string(characterName(id)) + " pegou " + displayName(name) + (amount > 1 ? " x" + std::to_string(amount) : ""));
                    }
                    else
                        game.inventory().removeQuiet(name, -amount);
                    break;
                }
                default: break;
            }
            break;
        }
    }
}

const char* Multiplayer::characterName(std::uint8_t id) { return id == 0 ? "Aren" : "Mira"; } // Host = Aren, Client = Mira

std::string Multiplayer::displayName(const std::string& item) // "ChaveNegra" -> "Chave Negra"
{
    std::string out;
    for (std::size_t i = 0; i < item.size(); ++i)
    {
        if (i > 0 && item[i] >= 'A' && item[i] <= 'Z' && item[i - 1] >= 'a' && item[i - 1] <= 'z')
            out += ' ';
        out += item[i] == '_' ? ' ' : item[i];
    }
    return out;
}

void Multiplayer::syncInventory(Game& game)
{
    for (const Game::NetMsg& m : game.takeNetOut())
    {
        if (m_net.connectedCount() == 0)
            continue;
        const auto data = net::PacketWriter(net::PacketType::ScriptMsg).u8(m_myId).str(m.key).i32(m.a).i32(m.b).data();
        if (isHost()) m_net.broadcast(data, true);
        else m_net.sendToHost(data, true);
    }
    for (const InventoryChange& c : game.inventory().takeChanges())
    {
        if (c.amount > 0)
            game.showToast(std::string(characterName(m_myId)) + " pegou " + displayName(c.name) + (c.amount > 1 ? " x" + std::to_string(c.amount) : ""));
        if (m_net.connectedCount() == 0)
            continue;
        const auto data = net::PacketWriter(net::PacketType::InventoryOp).u8(m_myId).str(c.name).str(c.icon).i32(c.amount).data();
        if (isHost()) m_net.broadcast(data, true);
        else m_net.sendToHost(data, true);
    }
}

std::string Multiplayer::partnerScene() const
{
    for (const auto& entry : m_remotes)
        if (entry.second.seen)
            return entry.second.state.scene;
    return {};
}

bool Multiplayer::partnerInMap() const
{
    for (const auto& entry : m_remotes)
        if (entry.second.seen && !entry.second.state.scene.empty())
            return true;
    return false;
}

void Multiplayer::tryResolveScene() // Host: os dois pediram a mesma cena?
{
    if (!isHost() || m_localReq.left <= 0.f || m_remoteReq.left <= 0.f || m_localReq.scene != m_remoteReq.scene)
        return;
    m_seed = std::random_device{}();
    m_net.broadcast(net::PacketWriter(net::PacketType::SceneGo).str(m_localReq.scene).u32(m_seed).data(), true);
    m_go = {m_localReq.scene, m_localReq.entrance};
    m_goReady = true;
    m_localReq.left = m_remoteReq.left = 0.f;
}

bool Multiplayer::together(const std::string& from, const std::string& to)
{
    static const char* const kCapitulo[] = {"igreja_sub", "mina", "dutos", "igreja3", "cemiterio", "final"};
    for (const char* s : kCapitulo)
        if (to == s)
            return true;
    return from.rfind("mansao", 0) == 0 && to.rfind("vila", 0) == 0; // sair da mansao para a vila = comeco do cap. 1
}

bool Multiplayer::gateScene(Game& game, const std::string& scene, const std::string& entrance)
{
    if (!active() || !partnerInMap())
        return true;
    // Casas, vilas etc.: cada um entra quando quiser, sem esperar (podem se separar para explorar).
    // So a troca de CAPITULO exige os dois: quem chega primeiro espera o outro chegar na mesma porta.
    if (!together(game.scene().name(), scene) || partnerScene() == scene)
        return true; // (parceiro ja la dentro: entra direto)
    m_localReq = {scene, entrance, 600.f};
    if (const Sprite p = game.findSprite("player"))
    {
        m_reqX = p.position().x;
        m_reqY = p.position().y;
    }
    m_remind = 0.f;
    if (isHost())
        tryResolveScene();
    else
        m_net.sendToHost(net::PacketWriter(net::PacketType::SceneReq).str(scene).str(entrance).data(), true);
    if (!m_goReady)
        game.showMessage("Aguardando o parceiro chegar aqui...", 3.f);
    return false; // a troca sai por takeSceneGo(), nos dois jogos ao mesmo tempo
}

bool Multiplayer::takeSceneGo(SceneGo& out)
{
    if (!m_goReady)
        return false;
    m_goReady = false;
    Script::seedRng(m_seed);
    out = m_go;
    return true;
}

void Multiplayer::sendLocal(Game& game)
{
    State s;
    Sprite p = game.findSprite("player");
    if (p)
    {
        const Entity& e = p.entity();
        s.scene = game.scene().name();
        s.texture = e.texture();
        s.x = e.position().x; s.y = e.position().y;
        s.sx = e.scale().x; s.sy = e.scale().y;
        s.layer = e.layer();
        s.frame = e.frame(); s.cols = e.frameColumns(); s.rows = e.frameRows();
        s.visible = e.visible();
    } // sem "player" (tela de titulo): scene vazia = "nao estou em nenhum mapa"
    const auto data = encode(m_myId, s);
    if (isHost())
        m_net.broadcast(data, false);
    else
        m_net.sendToHost(data, false);
}

void Multiplayer::applyRemotes(Game& game, float dt)
{
    World&            world = game.world();
    const std::string here = game.scene().name();
    for (auto& [id, rem] : m_remotes)
    {
        Entity* e = world.findByName(partnerName(id));
        const bool show = rem.seen && rem.state.scene == here && !rem.state.scene.empty();
        if (!show)
        {
            if (e)
                world.destroy(e->id()); // o parceiro esta em outro mapa (ou saiu)
            rem.placed = false;
            continue;
        }
        if (!e)
        {
            e = &world.createEntity(partnerName(id)); // sem script e sem colisor: so aparece
            rem.placed = false;
        }
        const State& s = rem.state;
        if (e->texture() != s.texture)
            e->setTexture(s.texture);
        if (e->frameColumns() != s.cols || e->frameRows() != s.rows)
            e->setFrames(s.cols, s.rows);
        e->setFrame(s.frame);
        e->setScale({s.sx, s.sy});
        e->setLayer(s.layer);
        e->setVisible(s.visible);
        const float dist = std::hypot(s.x - rem.shownX, s.y - rem.shownY);
        if (!rem.placed || dist > 96.f)
        {
            rem.shownX = s.x; rem.shownY = s.y;
            rem.placed = true;
        }
        else
        {
            const float k = std::min(1.f, dt * 18.f); // suaviza os 20 pacotes/s
            rem.shownX += (s.x - rem.shownX) * k;
            rem.shownY += (s.y - rem.shownY) * k;
        }
        e->setPosition({rem.shownX, rem.shownY});
    }
}

void Multiplayer::update(Game& game, float dt)
{
    game.setOnline(m_phase == Phase::Playing && m_net.running(), isHost());
    if (!m_net.running())
    {
        if (!m_remotes.empty())
            applyRemotes(game, dt); // remove o parceiro do mapa atual
        return;
    }
    if (const std::string agora = game.scene().name(); agora != m_here)
    {
        m_here = agora;
        if (m_localReq.left > 0.f && !isHost())
            m_net.sendToHost(net::PacketWriter(net::PacketType::SceneReq).str("").str("").data(), true);
        m_localReq.left = 0.f; // mudei de cena: o pedido de troca antigo nao vale mais
    }
    m_events.clear();
    m_net.poll(m_events);
    for (const net::NetEvent& ev : m_events)
        handle(game, ev);
    if (!m_net.running()) // cancel() ou fail() durante os eventos
        return;
    if (m_localReq.left > 0.f && !m_goReady)
    {
        const Sprite p = game.findSprite("player");
        if (p && std::hypot(p.position().x - m_reqX, p.position().y - m_reqY) > 48.f)
        {
            if (!isHost())
                m_net.sendToHost(net::PacketWriter(net::PacketType::SceneReq).str("").str("").data(), true);
            m_localReq.left = 0.f; // se afastou da porta: desistiu
            game.showMessage("Troca de capitulo cancelada.", 2.5f);
        }
        else if ((m_remind -= dt) <= 0.f)
        {
            m_remind = 4.f;
            game.showMessage("Aguardando o parceiro chegar aqui...", 3.f);
        }
    }
    if (m_remoteReq.left > 0.f)
        m_remoteReq.left -= dt;
    if (m_localReq.left > 0.f && (m_localReq.left -= dt) <= 0.f)
        game.showMessage("O parceiro nao veio. Troca de lugar cancelada.", 3.f);

    if (m_phase == Phase::Playing)
        syncInventory(game);
    else
        game.inventory().takeChanges(); // fora da partida em dupla ninguem le o log: nao deixa acumular

    if (m_phase == Phase::Playing && m_net.connectedCount() > 0)
    {
        m_sendAccum += dt;
        const float step = 1.f / std::max(1.f, m_config.sendRateHz);
        if (m_sendAccum >= step)
        {
            m_sendAccum = std::fmod(m_sendAccum, step);
            sendLocal(game);
        }
    }
    applyRemotes(game, dt);
    m_net.flush();
}
} // namespace easyrpg
