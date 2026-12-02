#pragma once

#include "EasyRPG/Input.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace easyrpg
{
/// Mudanca feita por script/jogador local (o multiplayer le e envia ao parceiro).
struct InventoryChange
{
    std::string name, icon;
    int         amount = 0; ///< > 0 pegou, < 0 tirou
};

struct InventoryItem
{
    std::string name;
    int         count = 0;
    std::string icon; ///< PNG opcional em assets/ (aparece na mochila)
};

/// Mochila do jogador: nomes de itens e quantidades. Serve para qualquer jogo
/// (pocoes, chaves, moedas...). A tecla I abre a mochila na tela.
class Inventory
{
public:
    /// Coloca itens na mochila. 'icon' so precisa ser dito na primeira vez.
    void add(const std::string& name, int amount = 1, const std::string& icon = "")
    {
        if (name.empty() || amount <= 0)
            return;
        m_changes.push_back({name, icon, amount});
        addQuiet(name, amount, icon);
    }

    /// Igual a add(), mas sem entrar no log (usado ao receber do parceiro).
    void addQuiet(const std::string& name, int amount, const std::string& icon = "")
    {
        if (name.empty() || amount <= 0)
            return;
        if (InventoryItem* item = find(name))
        {
            item->count += amount;
            if (!icon.empty())
                item->icon = icon;
        }
        else
            m_items.push_back({name, amount, icon});
    }

    /// Tira itens. Retorna false (sem mudar nada) se nao houver o suficiente.
    bool remove(const std::string& name, int amount = 1)
    {
        InventoryItem* item = find(name);
        if (!item || amount <= 0 || item->count < amount)
            return false;
        m_changes.push_back({name, "", -amount});
        return removeQuiet(name, amount);
    }

    /// Igual a remove(), mas sem log; tira no maximo o que existir.
    bool removeQuiet(const std::string& name, int amount)
    {
        InventoryItem* item = find(name);
        if (!item || amount <= 0)
            return false;
        amount = std::min(amount, item->count);
        item->count -= amount;
        if (item->count == 0)
            m_items.erase(std::remove_if(m_items.begin(), m_items.end(),
                                         [](const InventoryItem& i) { return i.count == 0; }),
                          m_items.end());
        return true;
    }

    int  count(const std::string& name) const
    {
        const InventoryItem* item = find(name);
        return item ? item->count : 0;
    }
    bool has(const std::string& name, int amount = 1) const { return count(name) >= amount; }
    void clear() { m_items.clear(); }
    /// Devolve (e zera) as mudancas locais desde a ultima chamada.
    std::vector<InventoryChange> takeChanges() { return std::exchange(m_changes, {}); }
    const std::vector<InventoryItem>& items() const { return m_items; }

    // Mochila na tela
    bool isOpen() const { return m_open; }
    void open() { if (m_enabled) m_open = true; }
    void close() { m_open = false; }
    void toggle() { if (m_open) close(); else open(); }
    /// false desliga a mochila (a tecla deixa de abrir).
    void setEnabled(bool enabled) { m_enabled = enabled; if (!enabled) m_open = false; }
    bool enabled() const { return m_enabled; }
    void setToggleKey(Key key) { m_key = key; }
    Key  toggleKey() const { return m_key; }

private:
    InventoryItem* find(const std::string& name)
    {
        for (auto& i : m_items)
            if (i.name == name)
                return &i;
        return nullptr;
    }
    const InventoryItem* find(const std::string& name) const
    {
        return const_cast<Inventory*>(this)->find(name);
    }

    std::vector<InventoryItem>   m_items;
    std::vector<InventoryChange> m_changes;
    bool                       m_open = false;
    bool                       m_enabled = true;
    Key                        m_key = Key::I;
};
} // namespace easyrpg
