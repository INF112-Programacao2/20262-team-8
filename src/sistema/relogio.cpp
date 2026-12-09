#include "sistema/relogio.hpp"
#include "util/data.hpp"
#include <ctime>
#include <stdexcept>

std::string Relogio::dataAtualDoComputador() {
    const std::time_t agora = std::time(nullptr);
    if (agora == static_cast<std::time_t>(-1)) {
        throw std::runtime_error("Não foi possível obter a data atual do sistema.");
    }

    const std::tm* dataLocal = std::localtime(&agora);
    if (dataLocal == nullptr) {
        throw std::runtime_error("Não foi possível converter a data atual do sistema.");
    }

    char data[11] = {};
    if (std::strftime(data, sizeof(data), "%Y-%m-%d", dataLocal) == 0) {
        throw std::runtime_error("Não foi possível formatar a data atual do sistema.");
    }
    return data;
}

// O relógio começa na data local do computador; o gestor pode avançá-lo para testes.
Relogio::Relogio() : data_(dataAtualDoComputador()), hora_(0) {}
// Retorna false se a data for invalida ou anterior a data atual do sistema.
bool Relogio::definirData(const std::string& data) {
    if (!Data::valida(data) || data < data_) {
        return false;
    }
    data_ = data;
    return true;
}

std::string Relogio::getData() const {
    return data_;
}
// Retorna true se a hora estiver entre 0 e 23. Caso contrario, retorna false.
bool Relogio::definirHora(int hora) {
    if (hora < 0 || hora > 23) {
        return false;
    }
    hora_ = hora;
    return true;
}

int Relogio::getHora() const {
    return hora_;
}
