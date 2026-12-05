#include "modelos/cliente.hpp"
#include "util/geradorId.hpp"
// Construtor da classe Cliente. Recebe o nome e o email do cliente.
Cliente::Cliente(const std::string& nome, const std::string& email) {
    id_ = proximoId<Cliente>();
    nome_ = nome;
    email_ = email;
    qtdReservas_ = 0;
    faltas_ = 0;
    desconto_ = 0;
}

int Cliente::getId() const {
    return id_;
}

std::string Cliente::getNome() const {
    return nome_;
}

std::string Cliente::getEmail() const {
    return email_;
}

int Cliente::getQtdReservas() const {
    return qtdReservas_;
}
// Retorna a reserva no indice informado. Retorna nullptr se o indice for invalido.
const Reserva* Cliente::getReserva(int indice) const {
    if (indice < 0 || indice >= qtdReservas_) {
        return nullptr;
    }
    return reservas_[indice];
}
// Adiciona uma reserva ao cliente, se houver espaço. Nao faz nada se a reserva for nullptr ou se o cliente ja tiver o maximo de reservas.
void Cliente::adicionarReserva(Reserva* reserva) {
    if (reserva == nullptr || qtdReservas_ >= MAX_RESERVAS) return;
    for (int i = 0; i < qtdReservas_; ++i) {
        if (reservas_[i] == reserva) return;
    }
    reservas_[qtdReservas_++] = reserva;
}
// Remove uma reserva do cliente, se ela existir. Nao faz nada se a reserva for nullptr ou se o cliente nao tiver a reserva.
void Cliente::removerReserva(Reserva* reserva) {
    for (int i = 0; i < qtdReservas_; ++i) {
        if (reservas_[i] == reserva) {
            for (int j = i; j < qtdReservas_ - 1; ++j) {
                reservas_[j] = reservas_[j + 1];
            }
            --qtdReservas_;
            reservas_[qtdReservas_] = nullptr;
            return;
        }
    }
}

int Cliente::getFaltas() const {
    return faltas_;
}

void Cliente::registrarFalta() {
    faltas_++;
}

void Cliente::zerarFaltas() {
    faltas_ = 0;
}
// Retorna true se o cliente estiver bloqueado (atingiu o limite de faltas sem aviso), false caso contrario.
bool Cliente::estaBloqueado() const {
    return faltas_ >= LIMITE_FALTAS;
}
// Retorna o percentual de desconto que o cliente tem para a proxima reserva.
int Cliente::getDescontoProximaReserva() const {
    return desconto_;
}
// Define o percentual de desconto que o cliente tem para a proxima reserva.
void Cliente::setDescontoProximaReserva(int percentual) {
    desconto_ = percentual;
}
// Recebe um cupom de desconto (em %) que vale para a proxima reserva. So troca o cupom se o novo for maior que o que o cliente ja tem.
void Cliente::receberCupom(int percentual) {
    if (percentual > desconto_) {
        desconto_ = percentual;
    }
}
