#include "sistema/servicoClientes.hpp"
#include "sistema/excecoes.hpp"
#include "util/limitesEntrada.hpp"
#include <memory>
#include <utility>

ServicoClientes::ServicoClientes(Mensagens& mensagens) : mensagens_(mensagens) {}
// Cadastra um cliente com nome e email. Retorna o id do cliente, ou -1 se der erro.
int ServicoClientes::cadastrar(const std::string& nome, const std::string& email) {
    mensagens_.limpar();
    if (nome.empty()) {
        throw ErroValidacao("O nome do cliente não pode ficar vazio.");
    }
    if (nome.size() > LimitesEntrada::NOME_CLIENTE) {
        throw ErroLimite("O nome do cliente excede 120 caracteres.");
    }
    if (email.empty()) {
        throw ErroValidacao("O e-mail do cliente não pode ficar vazio.");
    }
    if (email.size() > LimitesEntrada::CONTATO_CLIENTE) {
        throw ErroLimite("O e-mail excede o limite de 254 caracteres.");
    }
    if (email.find('@') == std::string::npos) {
        throw ErroValidacao("Informe um e-mail válido (precisa conter @).");
    }
    std::unique_ptr<Cliente> novo = std::make_unique<Cliente>(nome, email);
    const int id = novo->getId();
    clientes_.adicionar(std::move(novo));
    return id;
}
// Cadastra um cliente com nome e contato (email ou telefone). Retorna o id do cliente, ou -1 se der erro.
int ServicoClientes::cadastrarContato(const std::string& nome, const std::string& contato) {
    mensagens_.limpar();
    if (nome.empty()) {
        throw ErroValidacao("O nome do cliente não pode ficar vazio.");
    }
    if (nome.size() > LimitesEntrada::NOME_CLIENTE) {
        throw ErroLimite("O nome do cliente excede 120 caracteres.");
    }
    if (contato.empty()) {
        throw ErroValidacao("Informe um e-mail ou telefone para contato.");
    }
    if (contato.size() > LimitesEntrada::CONTATO_CLIENTE) {
        throw ErroLimite("O contato excede o limite de 254 caracteres.");
    }
    std::unique_ptr<Cliente> novo = std::make_unique<Cliente>(nome, contato);
    const int id = novo->getId();
    clientes_.adicionar(std::move(novo));
    return id;
}
// Desbloqueia um cliente, zerando suas faltas. Retorna true se conseguiu, false se nao existe o cliente.
bool ServicoClientes::desbloquear(int clienteId) {
    mensagens_.limpar();
    Cliente* cliente = achar(clienteId);
    if (cliente == nullptr) {
        throw ErroNaoEncontrado("Selecione um cliente.");
    }
    cliente->zerarFaltas();
    return true;
}

Cliente* ServicoClientes::achar(int id) const {
    return clientes_.buscarPorId(id);
}

int ServicoClientes::quantidade() const {
    return clientes_.tamanho();
}

Cliente* ServicoClientes::obter(int indice) const {
    return clientes_.obter(indice);
}
