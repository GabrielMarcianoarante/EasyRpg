#pragma once

// Framework minimo, sem dependencias externas.
#include <cmath>
#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace test
{
struct Case
{
    const char*           name;
    std::function<void()> body;
};
inline std::vector<Case>& cases()
{
    static std::vector<Case> all;
    return all;
}
inline int failures = 0;

struct Register
{
    Register(const char* name, std::function<void()> body) { cases().push_back({name, std::move(body)}); }
};

inline void fail(const char* file, int line, const std::string& what)
{
    ++failures;
    std::cerr << "  FALHA " << file << ':' << line << "  " << what << '\n';
}

inline int runAll()
{
    for (const auto& c : cases())
    {
        const int before = failures;
        try
        {
            c.body();
        }
        catch (const std::exception& e)
        {
            fail(c.name, 0, std::string("excecao inesperada: ") + e.what());
        }
        std::cout << (failures == before ? "[ok]    " : "[FALHA] ") << c.name << std::endl;
    }
    std::cout << cases().size() << " testes, " << failures << " falha(s)\n";
    return failures == 0 ? 0 : 1;
}
} // namespace test

#define TEST(name)                                              \
    static void name();                                         \
    static const test::Register register_##name(#name, name);   \
    static void name()
#define CHECK(expr) \
    do { if (!(expr)) test::fail(__FILE__, __LINE__, #expr); } while (false)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define CHECK_THROWS(expr)                                                  \
    do {                                                                    \
        bool thrown = false;                                                \
        try { (void)(expr); } catch (const easyrpg::Error&) { thrown = true; } \
        if (!thrown) test::fail(__FILE__, __LINE__, "esperava Error: " #expr); \
    } while (false)
