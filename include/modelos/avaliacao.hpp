#ifndef AVALIACAO_HPP
#define AVALIACAO_HPP

#include <string>

// Avaliacao feita por um cliente sobre uma quadra.
// reservaId pode ser -1 quando a avaliacao e direta, sem reserva vinculada.
// A avaliação pode estar associada a uma reserva concluída ou ser registrada
// diretamente para um espaço, conforme as regras do serviço de avaliações.
class Avaliacao {
public:
    // O id e gerado automaticamente.
    Avaliacao(int reservaId, int clienteId, int quadraId, int nota, const std::string& comentario);

    int getId() const;
    int getReservaId() const;
    int getClienteId() const;
    int getQuadraId() const;
    int getNota() const;
    std::string getComentario() const;

    // Nota 1 ou 2 conta como reclamacao (cliente insatisfeito).
    bool ehReclamacao() const;

private:
    int id_;
    int reservaId_;
    int clienteId_;
    int quadraId_;
    int nota_;
    std::string comentario_;
};

#endif
