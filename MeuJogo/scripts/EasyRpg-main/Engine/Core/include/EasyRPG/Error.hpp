#pragma once

#include <stdexcept>

namespace easyrpg
{
/// Excecao lancada por todas as falhas da engine (arquivo ausente, cena invalida etc.).
class Error : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};
} // namespace easyrpg
