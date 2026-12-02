#pragma once

// Definicao dos pacotes. Independente de ENet, da engine e do jogo.
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace easyrpg::net
{
enum class PacketType : std::uint8_t
{
    Hello = 1,   ///< Client -> Host: versao do protocolo.
    Welcome,     ///< Host -> Client: id do jogador e maximo de jogadores.
    Start,       ///< Host -> Client: a partida comecou.
    PlayerState, ///< Posicao/aparencia de um jogador (nao confiavel, 20x/s).
    Reject,      ///< Host -> Client: versao incompativel.
    SceneReq,    ///< Jogador chegou na porta: cena + entrada (confiavel).
    SceneGo,     ///< Host -> Client: os dois chegaram; troquem de cena agora (cena + semente).
    ScriptMsg,   ///< Mensagem livre entre scripts dos dois jogadores: quem, chave, a, b (confiavel).
    InventoryOp  ///< Mochila compartilhada: quem, item, quantidade (+ pegou, - tirou) e icone (confiavel).
};

/// Escreve um pacote (little-endian).
class PacketWriter
{
public:
    explicit PacketWriter(PacketType type) { m_data.push_back(static_cast<std::uint8_t>(type)); }

    PacketWriter& u8(std::uint8_t v) { m_data.push_back(v); return *this; }
    PacketWriter& u16(std::uint16_t v) { return u8(static_cast<std::uint8_t>(v)).u8(static_cast<std::uint8_t>(v >> 8)); }
    PacketWriter& u32(std::uint32_t v) { return u16(static_cast<std::uint16_t>(v)).u16(static_cast<std::uint16_t>(v >> 16)); }
    PacketWriter& i32(std::int32_t v) { return u32(static_cast<std::uint32_t>(v)); }
    PacketWriter& f32(float v)
    {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &v, sizeof bits);
        return u32(bits);
    }
    PacketWriter& str(const std::string& s)
    {
        const std::size_t n = s.size() > 255 ? 255 : s.size();
        u8(static_cast<std::uint8_t>(n));
        m_data.insert(m_data.end(), s.begin(), s.begin() + static_cast<std::ptrdiff_t>(n));
        return *this;
    }

    const std::vector<std::uint8_t>& data() const { return m_data; }

private:
    std::vector<std::uint8_t> m_data;
};

/// Le um pacote. Se faltar dado, ok() vira false e os valores lidos sao 0/vazio.
class PacketReader
{
public:
    explicit PacketReader(const std::vector<std::uint8_t>& data) : m_data(data)
    {
        if (data.empty())
            m_ok = false;
        else
            m_pos = 1;
    }

    bool       ok() const { return m_ok; }
    PacketType type() const { return m_data.empty() ? PacketType::Reject : static_cast<PacketType>(m_data[0]); }

    std::uint8_t u8()
    {
        if (m_pos + 1 > m_data.size()) { m_ok = false; return 0; }
        return m_data[m_pos++];
    }
    std::uint16_t u16() { const std::uint16_t lo = u8(); return static_cast<std::uint16_t>(lo | (static_cast<std::uint16_t>(u8()) << 8)); }
    std::uint32_t u32() { const std::uint32_t lo = u16(); return lo | (static_cast<std::uint32_t>(u16()) << 16); }
    std::int32_t  i32() { return static_cast<std::int32_t>(u32()); }
    float         f32()
    {
        const std::uint32_t bits = u32();
        float               v = 0.f;
        std::memcpy(&v, &bits, sizeof v);
        return v;
    }
    std::string str()
    {
        const std::size_t n = u8();
        if (m_pos + n > m_data.size()) { m_ok = false; return {}; }
        std::string s(m_data.begin() + static_cast<std::ptrdiff_t>(m_pos), m_data.begin() + static_cast<std::ptrdiff_t>(m_pos + n));
        m_pos += n;
        return s;
    }

private:
    const std::vector<std::uint8_t>& m_data;
    std::size_t                      m_pos = 0;
    bool                             m_ok = true;
};
} // namespace easyrpg::net
