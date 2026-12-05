#ifndef CLIENTE_HPP
#define CLIENTE_HPP

#include <string>

class Reserva;

// Mantém os dados de identificação, o histórico de reservas, as faltas
// sem aviso e o eventual cupom para a próxima reserva. A classe não é
// proprietária dos objetos Reserva apontados pelo histórico.
class Cliente {
public:
    // Com este numero de faltas sem aviso o cliente fica bloqueado.
    static const int LIMITE_FALTAS = 3;
    static const int MAX_RESERVAS = 500;

    // O id e gerado automaticamente.

    Cliente(const std::string& nome, const std::string& email);
    Cliente(const Cliente&) = delete;
    Cliente& operator=(const Cliente&) = delete;
    Cliente(Cliente&&) = delete;
    Cliente& operator=(Cliente&&) = delete;

    int getId() const;
    std::string getNome() const;
    std::string getEmail() const;

    // Reservas do cliente (so guarda referencias: quem libera a memoria
    // das reservas e o SistemaGestao).
    int getQtdReservas() const;
    const Reserva* getReserva(int indice) const;  // acesso somente para leitura
    // Faltas sem aviso
    int getFaltas() const;
    bool estaBloqueado() const;

    // Cupom de desconto (em %) que vale para a proxima reserva.
    int getDescontoProximaReserva() const;

private:
    // Alteracoes de estado ficam restritas aos objetos que aplicam as regras.
    friend class Reserva;
    friend class ServicoReservas;
    friend class ServicoClientes;
    friend class ServicoAvaliacoes;

    void adicionarReserva(Reserva* reserva);
    void removerReserva(Reserva* reserva);  // remove uma referencia sem destruir a reserva
    void registrarFalta();
    void zerarFaltas();
    void setDescontoProximaReserva(int percentual);
    void receberCupom(int percentual);

    int id_;
    std::string nome_;
    std::string email_;
    Reserva* reservas_[MAX_RESERVAS];
    int qtdReservas_;
    int faltas_;
    int desconto_;
};

#endif
