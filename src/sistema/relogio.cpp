#include "sistema/relogio.hpp"
#include "util/data.hpp"
// Construtor da classe Relogio. Inicializa a data e a hora com valores padrao.
Relogio::Relogio() {
    data_ = "2026-10-31";
    hora_ = 0;
}
// Retorna true se a data for valida e a hora estiver entre 0 e 23. Caso contrario, retorna false.
bool Relogio::definirData(const std::string& data) {
    if (!Data::valida(data)) {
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
