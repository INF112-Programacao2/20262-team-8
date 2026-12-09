#ifndef RELOGIO_HPP
#define RELOGIO_HPP

#include <string>

// Data e hora simuladas. A data inicial vem do computador e depois so pode
// avancar; o gestor pode ajustar a hora normalmente para facilitar testes.

class Relogio {
public:
    Relogio();

    static std::string dataAtualDoComputador();

    bool definirData(const std::string& data);

    std::string getData() const;

    bool definirHora(int hora);

    int getHora() const;

private:
    std::string data_;
    int hora_;
};

#endif
