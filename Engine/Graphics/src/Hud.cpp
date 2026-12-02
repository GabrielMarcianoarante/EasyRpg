#include <unordered_map>
#include <cctype>
#include "Graphics/src/Hud.hpp"
#include "Resources/src/ResourceAccess.hpp"

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace easyrpg::detail
{
namespace
{
// Fonte 5x7 embutida (ASCII 32..126): cada letra e 5 colunas, bit 0 = linha de cima.
// Assim o jogo mostra texto sem precisar de nenhum arquivo de fonte.
constexpr std::uint8_t kFont[95][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x5F, 0x00, 0x00}, {0x00, 0x07, 0x00, 0x07, 0x00},
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, {0x24, 0x2A, 0x7F, 0x2A, 0x12}, {0x23, 0x13, 0x08, 0x64, 0x62},
    {0x36, 0x49, 0x56, 0x20, 0x50}, {0x00, 0x05, 0x03, 0x00, 0x00}, {0x00, 0x1C, 0x22, 0x41, 0x00},
    {0x00, 0x41, 0x22, 0x1C, 0x00}, {0x2A, 0x1C, 0x7F, 0x1C, 0x2A}, {0x08, 0x08, 0x3E, 0x08, 0x08},
    {0x00, 0x80, 0x70, 0x30, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08}, {0x00, 0x00, 0x60, 0x60, 0x00},
    {0x20, 0x10, 0x08, 0x04, 0x02}, {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x72, 0x49, 0x49, 0x49, 0x46}, {0x21, 0x41, 0x49, 0x4D, 0x33}, {0x18, 0x14, 0x12, 0x7F, 0x10},
    {0x27, 0x45, 0x45, 0x45, 0x39}, {0x3C, 0x4A, 0x49, 0x49, 0x31}, {0x41, 0x21, 0x11, 0x09, 0x07},
    {0x36, 0x49, 0x49, 0x49, 0x36}, {0x46, 0x49, 0x49, 0x29, 0x1E}, {0x00, 0x00, 0x14, 0x00, 0x00},
    {0x00, 0x40, 0x34, 0x00, 0x00}, {0x00, 0x08, 0x14, 0x22, 0x41}, {0x14, 0x14, 0x14, 0x14, 0x14},
    {0x00, 0x41, 0x22, 0x14, 0x08}, {0x02, 0x01, 0x59, 0x09, 0x06}, {0x3E, 0x41, 0x5D, 0x59, 0x4E},
    {0x7C, 0x12, 0x11, 0x12, 0x7C}, {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22},
    {0x7F, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01},
    {0x3E, 0x41, 0x41, 0x51, 0x73}, {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00},
    {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
    {0x7F, 0x02, 0x1C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E},
    {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46},
    {0x26, 0x49, 0x49, 0x49, 0x32}, {0x03, 0x01, 0x7F, 0x01, 0x03}, {0x3F, 0x40, 0x40, 0x40, 0x3F},
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63},
    {0x03, 0x04, 0x78, 0x04, 0x03}, {0x61, 0x59, 0x49, 0x4D, 0x43}, {0x00, 0x7F, 0x41, 0x41, 0x41},
    {0x02, 0x04, 0x08, 0x10, 0x20}, {0x00, 0x41, 0x41, 0x41, 0x7F}, {0x04, 0x02, 0x01, 0x02, 0x04},
    {0x40, 0x40, 0x40, 0x40, 0x40}, {0x00, 0x03, 0x07, 0x08, 0x00}, {0x20, 0x54, 0x54, 0x78, 0x40},
    {0x7F, 0x28, 0x44, 0x44, 0x38}, {0x38, 0x44, 0x44, 0x44, 0x28}, {0x38, 0x44, 0x44, 0x28, 0x7F},
    {0x38, 0x54, 0x54, 0x54, 0x18}, {0x00, 0x08, 0x7E, 0x09, 0x02}, {0x18, 0xA4, 0xA4, 0x9C, 0x78},
    {0x7F, 0x08, 0x04, 0x04, 0x78}, {0x00, 0x44, 0x7D, 0x40, 0x00}, {0x20, 0x40, 0x40, 0x3D, 0x00},
    {0x7F, 0x10, 0x28, 0x44, 0x00}, {0x00, 0x41, 0x7F, 0x40, 0x00}, {0x7C, 0x04, 0x78, 0x04, 0x78},
    {0x7C, 0x08, 0x04, 0x04, 0x78}, {0x38, 0x44, 0x44, 0x44, 0x38}, {0xFC, 0x18, 0x24, 0x24, 0x18},
    {0x18, 0x24, 0x24, 0x18, 0xFC}, {0x7C, 0x08, 0x04, 0x04, 0x08}, {0x48, 0x54, 0x54, 0x54, 0x24},
    {0x04, 0x04, 0x3F, 0x44, 0x24}, {0x3C, 0x40, 0x40, 0x20, 0x7C}, {0x1C, 0x20, 0x40, 0x20, 0x1C},
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, {0x44, 0x28, 0x10, 0x28, 0x44}, {0x4C, 0x90, 0x90, 0x90, 0x7C},
    {0x44, 0x64, 0x54, 0x4C, 0x44}, {0x00, 0x08, 0x36, 0x41, 0x00}, {0x00, 0x00, 0x77, 0x00, 0x00},
    {0x00, 0x41, 0x36, 0x08, 0x00}, {0x02, 0x01, 0x02, 0x04, 0x02}};

constexpr int kCellW = 6; // 5 colunas + 1 de espaco
constexpr int kCellH = 8;

const sf::Texture& fontTexture()
{
    static const std::unique_ptr<sf::Texture> texture = [] {
        sf::Image image(sf::Vector2u{95u * kCellW, kCellH}, sf::Color::Transparent);
        for (unsigned g = 0; g < 95; ++g)
            for (unsigned col = 0; col < 5; ++col)
                for (unsigned row = 0; row < 8; ++row)
                    if (kFont[g][col] & (1u << row))
                        image.setPixel({g * kCellW + col, row}, sf::Color::White);
        auto t = std::make_unique<sf::Texture>();
        if (!t->loadFromImage(image))
            return std::unique_ptr<sf::Texture>();
        return t;
    }();
    static const sf::Texture empty;
    return texture ? *texture : empty;
}

// Troca letras acentuadas pela letra simples (a fonte so tem ASCII).
std::string foldAccents(const std::string& text)
{
    std::string out;
    for (std::size_t i = 0; i < text.size();)
    {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c < 0x80)
        {
            out += static_cast<char>(c);
            ++i;
            continue;
        }
        unsigned cp = 0;
        int      len = 1;
        if ((c & 0xE0) == 0xC0 && i + 1 < text.size())
        {
            cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(text[i + 1]) & 0x3Fu);
            len = 2;
        }
        else if ((c & 0xF0) == 0xE0)
            len = 3;
        else if ((c & 0xF8) == 0xF0)
            len = 4;
        i += static_cast<std::size_t>(len);
        char base = '?';
        if (cp >= 0xC0 && cp <= 0xC5) base = 'A';
        else if (cp == 0xC7) base = 'C';
        else if (cp >= 0xC8 && cp <= 0xCB) base = 'E';
        else if (cp >= 0xCC && cp <= 0xCF) base = 'I';
        else if (cp == 0xD1) base = 'N';
        else if ((cp >= 0xD2 && cp <= 0xD6)) base = 'O';
        else if (cp >= 0xD9 && cp <= 0xDC) base = 'U';
        else if (cp >= 0xE0 && cp <= 0xE5) base = 'a';
        else if (cp == 0xE7) base = 'c';
        else if (cp >= 0xE8 && cp <= 0xEB) base = 'e';
        else if (cp >= 0xEC && cp <= 0xEF) base = 'i';
        else if (cp == 0xF1) base = 'n';
        else if (cp >= 0xF2 && cp <= 0xF6) base = 'o';
        else if (cp >= 0xF9 && cp <= 0xFC) base = 'u';
        out += base;
    }
    return out;
}

float textWidth(const std::string& text, float scale)
{
    return static_cast<float>(foldAccents(text).size() * kCellW) * scale;
}

void drawText(sf::RenderTarget& target, const std::string& text, sf::Vector2f position, float scale, sf::Color color)
{
    const sf::Texture& texture = fontTexture();
    if (texture.getSize().x == 0)
        return;
    sf::VertexArray quads(sf::PrimitiveType::Triangles);
    float           x = position.x;
    for (const char ch : foldAccents(text))
    {
        const int glyph = (ch >= 32 && ch <= 126) ? ch - 32 : '?' - 32;
        const float u = static_cast<float>(glyph * kCellW);
        const sf::Vector2f p0{x, position.y}, p1{x + kCellW * scale, position.y},
            p2{x + kCellW * scale, position.y + kCellH * scale}, p3{x, position.y + kCellH * scale};
        const sf::Vector2f t0{u, 0.f}, t1{u + kCellW, 0.f}, t2{u + kCellW, kCellH}, t3{u, kCellH};
        quads.append({p0, color, t0});
        quads.append({p1, color, t1});
        quads.append({p2, color, t2});
        quads.append({p0, color, t0});
        quads.append({p2, color, t2});
        quads.append({p3, color, t3});
        x += kCellW * scale;
    }
    sf::RenderStates states;
    states.texture = &texture;
    target.draw(quads, states);
}

void drawBox(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size)
{
    sf::RectangleShape box(size);
    box.setPosition(position);
    box.setFillColor(sf::Color(12, 12, 26, 235));
    box.setOutlineColor(sf::Color(255, 220, 90, 210));
    box.setOutlineThickness(2.f);
    target.draw(box);
}
std::vector<std::string> wrapText(const std::string& raw, std::size_t perLine)
{
    std::vector<std::string> lines;
    std::string              line, word;
    const std::string        text = foldAccents(raw) + " ";
    for (const char ch : text)
    {
        if (ch != ' ' && ch != '\n')
        {
            word += ch;
            continue;
        }
        while (word.size() > perLine) // palavra maior que a linha: quebra no meio, nunca sai da caixa
        {
            if (!line.empty())
                lines.push_back(std::exchange(line, ""));
            lines.push_back(word.substr(0, perLine));
            word.erase(0, perLine);
        }
        if (!line.empty() && line.size() + 1 + word.size() > perLine)
            lines.push_back(std::exchange(line, ""));
        line += (line.empty() ? "" : " ") + word;
        word.clear();
        if (ch == '\n')
            lines.push_back(std::exchange(line, ""));
    }
    if (!line.empty())
        lines.push_back(line);
    return lines;
}

void drawRect(sf::RenderTarget& target, float x, float y, float w, float h, sf::Color c)
{
    sf::RectangleShape r({w, h});
    r.setPosition({x, y});
    r.setFillColor(c);
    target.draw(r);
}

// Tempo e estado de animacao da interface (independe de dt: a Hud so desenha).
float uiNow()
{
    static const sf::Clock clock;
    return clock.getElapsedTime().asSeconds();
}
float g_promptScale = 1.15f; // acessibilidade: tamanho do aviso de interacao (menu de controles)
float g_objShow = -100.f;    // quando o cartao de objetivo foi revelado pela ultima vez
float easeBack(float x) { x = std::clamp(x, 0.f, 1.f); const float c = 1.7f; return 1.f + (c + 1.f) * std::pow(x - 1.f, 3.f) + c * std::pow(x - 1.f, 2.f); }
float easeOut(float x) { x = std::clamp(x, 0.f, 1.f); return 1.f - std::pow(1.f - x, 3.f); }

// Aviso de interacao ("[E] Examinar"): balao sobre o jogador, entra com um "pulo" e flutua de leve.
void drawPrompt(sf::RenderTarget& target, Vec2 logical, float scale, const std::string& raw, int slot, const Vec2* anchor)
{
    std::string key, label = raw;
    if (raw.size() > 3 && raw[0] == '[')
        if (const auto close = raw.find(']'); close != std::string::npos)
        {
            key = raw.substr(1, close - 1);
            label = raw.substr(close + 1);
            label.erase(0, label.find_first_not_of(' '));
        }
    const float t = uiNow();
    static float      inicio[2] = {-100.f, -100.f}, visto[2] = {-100.f, -100.f};
    static std::string ultimo[2];
    if (t - visto[slot] > 0.15f || ultimo[slot] != raw) // acabou de aparecer (ou mudou): reinicia a animacao
        inicio[slot] = t;
    visto[slot] = t;
    ultimo[slot] = raw;
    const float age = t - inicio[slot], pop = easeBack(age / 0.28f), al = std::clamp(age / 0.15f, 0.f, 1.f);
    auto        cor = [&](int r, int g, int b, int a) { return sf::Color(static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b), static_cast<std::uint8_t>(static_cast<float>(a) * al)); };

    float ps = scale * g_promptScale;
    auto  measure = [&](float f) { return textWidth(label, f) + (key.empty() ? 0.f : textWidth(key, f) + 6.f * f + 5.f * f) + 14.f * f; };
    while (ps > 1.f && measure(ps) > logical.x - 16.f * scale)
        ps -= 0.25f;
    ps *= 0.75f + 0.25f * pop; // nasce menor e cresce ate o tamanho final
    const float h = 14.f * ps, w = measure(ps), tail = 4.f * ps;
    const float rise = (1.f - easeOut(age / 0.28f)) * 8.f * scale; // sobe ao aparecer
    sf::Vector2f o{(logical.x - w) / 2.f, logical.y - 40.f * scale - h - static_cast<float>(slot) * (h + 6.f * scale)};
    if (anchor) // em cima da cabeca do jogador, nunca sai da tela
    {
        o = {std::clamp(anchor->x - w / 2.f, 6.f * scale, std::max(6.f * scale, logical.x - w - 6.f * scale)),
             std::max(6.f * scale, anchor->y - 6.f * scale - tail - h - static_cast<float>(slot) * (h + 4.f * scale) + rise + std::sin(t * 4.f) * scale)};
        if (slot == 0)
        {
            sf::ConvexShape seta(3);
            const float     ax = std::clamp(anchor->x, o.x + 8.f * ps, o.x + w - 8.f * ps), ay = o.y + h;
            seta.setPoint(0, {ax - 3.f * ps, ay - 1.f});
            seta.setPoint(1, {ax + 3.f * ps, ay - 1.f});
            seta.setPoint(2, {ax, ay + tail});
            seta.setFillColor(cor(255, 220, 90, 255));
            target.draw(seta);
        }
    }
    sf::RectangleShape box({w, h});
    box.setPosition(o);
    box.setFillColor(cor(10, 10, 22, 235));
    box.setOutlineColor(cor(255, 220, 90, 190 + static_cast<int>(65.f * std::sin(t * 5.f))));
    box.setOutlineThickness(std::max(1.f, scale));
    target.draw(box);
    float x = o.x + 7.f * ps;
    if (!key.empty())
    {
        const float kw = textWidth(key, ps) + 6.f * ps;
        sf::RectangleShape cap({kw, h - 4.f * ps});
        cap.setPosition({x, o.y + 2.f * ps});
        cap.setFillColor(cor(255, 220, 90, 255));
        target.draw(cap);
        drawText(target, key, {x + 3.f * ps, o.y + (h - 8.f * ps) / 2.f}, ps, cor(20, 20, 30, 255));
        x += kw + 5.f * ps;
    }
    drawText(target, label, {x, o.y + (h - 8.f * ps) / 2.f}, ps, cor(255, 255, 255, 255));
}
} // namespace

void drawHud(sf::RenderTarget& target, Vec2 logical, const Inventory& inventory, const std::string& message,
             const std::pair<std::string, std::string>* dialogue, ResourceManager& resources)
{
    const float scale = std::max(1.f, std::floor(logical.y / 320.f)); // texto cresce com a tela
    const float lineH = 12.f * scale;

    if (inventory.isOpen())
    {
        const auto& items = inventory.items();
        const float width = std::min(logical.x - 20.f, 220.f * scale);
        const float height = lineH * static_cast<float>(std::max<std::size_t>(items.size(), 1) + 2) + 8.f * scale;
        const sf::Vector2f origin{(logical.x - width) / 2.f, (logical.y - height) / 2.f};
        drawBox(target, origin, {width, height});
        drawText(target, "MOCHILA (I fecha)", {origin.x + 8.f * scale, origin.y + 6.f * scale},
                 scale, sf::Color(255, 220, 90));
        float y = origin.y + 6.f * scale + lineH * 1.5f;
        if (items.empty())
            drawText(target, "(vazia)", {origin.x + 8.f * scale, y}, scale, sf::Color(170, 170, 190));
        for (const InventoryItem& item : items)
        {
            float x = origin.x + 8.f * scale;
            if (!item.icon.empty())
                if (const sf::Texture* icon = ResourceAccess::texture(resources, item.icon))
                {
                    sf::Sprite sprite(*icon);
                    const auto size = icon->getSize();
                    const float fit = (lineH - 2.f) / static_cast<float>(std::max({size.x, size.y, 1u}));
                    sprite.setScale({fit, fit});
                    sprite.setPosition({x, y - 1.f});
                    target.draw(sprite);
                    x += lineH + 4.f * scale;
                }
            drawText(target, item.name, {x, y}, scale, sf::Color::White);
            const std::string amount = "x" + std::to_string(item.count);
            drawText(target, amount, {origin.x + width - 8.f * scale - textWidth(amount, scale), y}, scale,
                     sf::Color(150, 255, 150));
            y += lineH;
        }
    }

    if (dialogue)
    {
        const float width = logical.x - 24.f * scale;
        // retrato pixel art de quem fala: assets/retrato_<nome>.png (16x16); sem arquivo, sem retrato
        const sf::Texture* retrato = nullptr;
        if (!dialogue->first.empty())
        {
            static std::unordered_map<std::string, const sf::Texture*> cache;
            std::string chave = foldAccents(dialogue->first);
            for (char& ch : chave)
                ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            auto it = cache.find(chave);
            if (it == cache.end())
                it = cache.emplace(chave, ResourceAccess::texture(resources, "retrato_" + chave + ".png")).first;
            retrato = it->second;
        }
        const float portraitSize = 48.f * scale;
        const float indent = retrato ? portraitSize + 8.f * scale : 0.f;
        const auto  perLine = static_cast<std::size_t>(std::max(8.f, (width - 20.f * scale - indent) / (kCellW * scale)));
        const auto lines = wrapText(dialogue->second, perLine);
        const float rows = static_cast<float>(lines.size() + (dialogue->first.empty() ? 0 : 1));
        float height = lineH * (rows + 1.f) + 10.f * scale;
        if (retrato)
            height = std::max(height, portraitSize + 16.f * scale);
        const sf::Vector2f origin{12.f * scale, logical.y - height - 10.f * scale};
        drawBox(target, origin, {width, height});
        const float tx = origin.x + 10.f * scale + indent;
        if (retrato)
        {
            const sf::Vector2f pos{origin.x + 8.f * scale, origin.y + 8.f * scale};
            sf::RectangleShape moldura({portraitSize + 4.f * scale, portraitSize + 4.f * scale});
            moldura.setPosition({pos.x - 2.f * scale, pos.y - 2.f * scale});
            moldura.setFillColor(sf::Color(10, 10, 20));
            moldura.setOutlineColor(sf::Color(255, 220, 90));
            moldura.setOutlineThickness(scale);
            target.draw(moldura);
            sf::Sprite foto(*retrato);
            const auto tam = retrato->getSize();
            foto.setScale({portraitSize / static_cast<float>(std::max(1u, tam.x)), portraitSize / static_cast<float>(std::max(1u, tam.y))});
            foto.setPosition(pos);
            target.draw(foto);
        }
        float y = origin.y + 6.f * scale;
        if (!dialogue->first.empty())
        {
            drawText(target, dialogue->first, {tx, y}, scale, sf::Color(255, 220, 90));
            y += lineH;
        }
        for (const auto& l : lines)
        {
            drawText(target, l, {tx, y}, scale, sf::Color::White);
            y += lineH;
        }
        drawText(target, "[Enter]", {origin.x + width - 10.f * scale - textWidth("[Enter]", scale), origin.y + height - lineH},
                 scale, sf::Color(150, 255, 150));
    }
    else if (!message.empty())
    {
        const auto  perLine = static_cast<std::size_t>(std::max(8.f, (logical.x - 44.f * scale) / (kCellW * scale)));
        const auto  lines = wrapText(message, perLine);
        float       widest = 0.f;
        for (const auto& l : lines)
            widest = std::max(widest, textWidth(l, scale));
        const float width = std::min(logical.x - 20.f, widest + 20.f * scale);
        const float height = lineH * static_cast<float>(std::max<std::size_t>(1, lines.size())) + 10.f * scale;
        const sf::Vector2f origin{(logical.x - width) / 2.f, logical.y - height - 12.f * scale};
        drawBox(target, origin, {width, height});
        for (std::size_t i = 0; i < lines.size(); ++i)
            drawText(target, lines[i], {origin.x + 10.f * scale, origin.y + 5.f * scale + lineH * static_cast<float>(i)}, scale, sf::Color::White);
    }
}

void drawToasts(sf::RenderTarget& target, Vec2 logical, const std::vector<std::pair<std::string, float>>& toasts)
{
    const float scale = std::max(1.f, std::floor(logical.y / 320.f));
    const float lineH = 12.f * scale;
    float       y = 8.f * scale;
    for (const auto& [text, left] : toasts)
    {
        const float width = std::min(logical.x - 16.f, textWidth(text, scale) + 16.f * scale);
        const float height = lineH + 8.f * scale;
        const float slide = left < 0.3f ? (0.3f - left) / 0.3f * (width + 10.f) : 0.f; // sai deslizando para a direita
        drawBox(target, {logical.x - width - 8.f * scale + slide, y}, {width, height});
        drawText(target, text, {logical.x - width - 8.f * scale + 8.f * scale + slide, y + 4.f * scale}, scale, sf::Color(255, 235, 150));
        y += height + 4.f * scale;
    }
}

void drawUi(sf::RenderTarget& target, Vec2 logical, const std::map<std::string, HudText>& texts,
            const std::map<std::string, HudBar>& bars, const Choice& choice, const Vec2* anchor)
{
    const float scale = std::max(1.f, std::floor(logical.y / 320.f));
    const float lineH = 12.f * scale;

    for (const auto& [key, bar] : bars)
    {
        const sf::Vector2f size{bar.width, 5.f * scale};
        sf::RectangleShape back(size);
        back.setPosition({bar.x, bar.y});
        back.setFillColor(sf::Color(20, 20, 30, 220));
        back.setOutlineColor(sf::Color(230, 230, 255));
        back.setOutlineThickness(1.f);
        target.draw(back);
        sf::RectangleShape fill({size.x * bar.fraction, size.y});
        fill.setPosition({bar.x, bar.y});
        fill.setFillColor(sf::Color(bar.color.r, bar.color.g, bar.color.b, bar.color.a));
        target.draw(fill);
    }
    for (const auto& [key, t] : texts)
    {
        if (key == "dica" || key == "combinar")
        {
            drawPrompt(target, logical, scale, t.text, key == "dica" ? 0 : 1, anchor);
            continue;
        }
        if (key == "objetivo") // cartao que entra deslizando, fica uns segundos e sai; Tab (ou novo objetivo) chama de volta
        {
            std::string body = t.text;
            if (body.rfind("Objetivo:", 0) == 0)
                body.erase(0, body.find_first_not_of(' ', 9));
            static std::string anterior;
            if (body != anterior) { anterior = body; g_objShow = uiNow(); }
            const float age = uiNow() - g_objShow;
            const float p = easeOut(age / 0.4f) * (1.f - easeOut((age - 6.f) / 0.4f)); // 1 = totalmente na tela
            const auto  ol = wrapText(body, static_cast<std::size_t>(std::max(10.f, logical.x * 0.45f / (kCellW * scale))));
            float       ow = textWidth("OBJETIVO", scale);
            for (const auto& l : ol)
                ow = std::max(ow, textWidth(l, scale));
            const float cw = ow + 18.f * scale, oh = lineH * static_cast<float>(ol.size() + 1) + 8.f * scale;
            const float ox = 8.f * scale - (1.f - p) * (cw + 12.f * scale);
            auto        a8 = [&](int v) { return static_cast<std::uint8_t>(static_cast<float>(v) * std::clamp(p * 1.5f, 0.f, 1.f)); };
            if (p > 0.01f)
            {
                sf::RectangleShape card({cw, oh});
                card.setPosition({ox, 8.f * scale});
                card.setFillColor(sf::Color(10, 10, 22, a8(220)));
                target.draw(card);
                sf::RectangleShape bar({3.f * scale, oh});
                bar.setPosition({ox, 8.f * scale});
                bar.setFillColor(sf::Color(255, 220, 90, a8(255)));
                target.draw(bar);
                drawText(target, "OBJETIVO", {ox + 9.f * scale, 12.f * scale}, scale, sf::Color(255, 220, 90, a8(255)));
                for (std::size_t i = 0; i < ol.size(); ++i)
                    drawText(target, ol[i], {ox + 9.f * scale, 12.f * scale + lineH * static_cast<float>(i + 1)}, scale, sf::Color(255, 255, 255, a8(255)));
            }
            if (p < 0.99f) // recolhido: so uma abinha discreta lembrando onde achar
            {
                const float ta = (1.f - p) * 150.f;
                const std::string dica = "[Tab] Objetivo";
                drawRect(target, 8.f * scale, 8.f * scale, textWidth(dica, scale) + 8.f * scale, 12.f * scale, sf::Color(10, 10, 22, static_cast<std::uint8_t>(ta * 0.8f)));
                drawText(target, dica, {12.f * scale, 10.f * scale}, scale, sf::Color(255, 220, 90, static_cast<std::uint8_t>(ta)));
            }
            continue;
        }
        const auto perLine = static_cast<std::size_t>(std::max(8.f, (logical.x - t.x - 8.f * scale) / (kCellW * scale)));
        const auto lines = wrapText(t.text, perLine);
        float      widest = 0.f;
        for (const auto& l : lines)
            widest = std::max(widest, textWidth(l, scale));
        if (!lines.empty()) // fundo escuro: o texto le bem sobre qualquer mapa
        {
            sf::RectangleShape bg({widest + 8.f * scale, lineH * static_cast<float>(lines.size()) + 2.f * scale});
            bg.setPosition({t.x - 4.f * scale, t.y - 2.f * scale});
            bg.setFillColor(sf::Color(8, 8, 18, 170));
            target.draw(bg);
        }
        for (std::size_t i = 0; i < lines.size(); ++i)
            drawText(target, lines[i], {t.x, t.y + lineH * static_cast<float>(i)}, scale, sf::Color(t.color.r, t.color.g, t.color.b, t.color.a));
    }

    if (!choice.open)
        return;
    const auto  perLine = static_cast<std::size_t>(std::max(8.f, (logical.x * 0.9f - 24.f * scale) / (kCellW * scale)));
    const auto  promptLines = wrapText(choice.prompt, perLine);
    float widest = 0.f;
    for (const auto& l : promptLines)
        widest = std::max(widest, textWidth(l, scale));
    for (const auto& option : choice.options)
        widest = std::max(widest, textWidth("> " + option, scale));
    const float width = std::min(widest + 24.f * scale, logical.x - 12.f * scale);
    const float rows = static_cast<float>(choice.options.size() + promptLines.size());
    const float height = lineH * rows + 12.f * scale;
    const sf::Vector2f origin{logical.x - width - 12.f * scale, logical.y - height - 10.f * scale};
    drawBox(target, origin, {width, height});
    float y = origin.y + 6.f * scale;
    for (const auto& l : promptLines)
    {
        drawText(target, l, {origin.x + 12.f * scale, y}, scale, sf::Color(255, 220, 90));
        y += lineH;
    }
    for (std::size_t i = 0; i < choice.options.size(); ++i)
    {
        const bool on = static_cast<int>(i) == choice.cursor;
        drawText(target, (on ? "> " : "  ") + choice.options[i], {origin.x + 12.f * scale, y}, scale,
                 on ? sf::Color(150, 255, 150) : sf::Color::White);
        y += lineH;
    }
}

void drawCanvas(sf::RenderTarget& target, const Canvas& canvas, ResourceManager& resources)
{
    for (const CanvasCmd& c : canvas.commands())
    {
        const sf::Color fill(c.fill.r, c.fill.g, c.fill.b, c.fill.a);
        switch (c.type)
        {
        case CanvasCmd::Type::Rect:
        {
            sf::RectangleShape box({c.w, c.h});
            box.setPosition({c.x, c.y});
            box.setFillColor(fill);
            if (c.thickness > 0.f)
            {
                box.setOutlineColor(sf::Color(c.outline.r, c.outline.g, c.outline.b, c.outline.a));
                box.setOutlineThickness(c.thickness);
            }
            target.draw(box);
            break;
        }
        case CanvasCmd::Type::Text:
            drawText(target, c.text, {c.x, c.y}, c.scale, fill);
            break;
        case CanvasCmd::Type::Image:
            if (const sf::Texture* texture = ResourceAccess::texture(resources, c.text))
            {
                sf::Sprite sprite(*texture);
                const auto size = texture->getSize();
                if (c.w > 0.f && c.h > 0.f && size.x > 0 && size.y > 0)
                    sprite.setScale({c.w / static_cast<float>(size.x), c.h / static_cast<float>(size.y)});
                sprite.setPosition({c.x, c.y});
                sprite.setColor(fill);
                target.draw(sprite);
            }
            break;
        }
    }
}
void revealObjective() { g_objShow = uiNow(); }
void setPromptScale(float s) { g_promptScale = std::clamp(s, 0.5f, 3.f); }
} // namespace easyrpg::detail
