// Itens/papeis do chao compartilhados na dupla. Chave = "coletado:<cena>:<entidade>" (vale para sempre, em qualquer cena).
// Quem pega avisa o parceiro (netSend "coleta:<cena>:<entidade>"); o Jogador do parceiro marca a chave e some com o objeto.
#pragma once
#include <string>

namespace coleta
{
inline std::string chave(const std::string& cena, const std::string& nome) { return "coletado:" + cena + ":" + nome; }
inline std::string msg(const std::string& cena, const std::string& nome) { return "coleta:" + cena + ":" + nome; }
} // namespace coleta
