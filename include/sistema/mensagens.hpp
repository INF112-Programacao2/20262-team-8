#ifndef MENSAGENS_HPP
#define MENSAGENS_HPP

#include <string>

// Guarda a ultima mensagem de erro e o ultimo aviso do sistema.
// Todos os servicos escrevem aqui, e o SistemaGestao devolve para a interface.
class Mensagens {
public:
    // Comeca sem erro e sem aviso.
    Mensagens();

    // Apaga o erro e o aviso. Cada operacao dos servicos comeca chamando isto.
    void limpar();
    // Substitui o erro atual (quem trata a excecao do sistema grava a mensagem aqui).
    void erro(const std::string& texto);
    // Substitui o aviso atual (informacao sobre o que a operacao causou: cupom, reembolso...).
    void aviso(const std::string& texto);
    // Junta mais texto ao aviso atual, sem apagar o que ja existe.
    void acrescentarAviso(const std::string& texto);

    // Vazio quando a ultima operacao nao falhou / nao gerou aviso.
    std::string getErro() const;
    std::string getAviso() const;

private:
    std::string erro_;
    std::string aviso_;
};

#endif