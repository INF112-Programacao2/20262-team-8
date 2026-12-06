#ifndef RESERVA_HPP
#define RESERVA_HPP

#include <string>
#include "enums/StatusReserva.hpp"
#include "modelos/cliente.hpp"
#include "modelos/quadra.hpp"

// Armazena data, horário, duração, valor, desconto e estado da reserva.
// Mantém referências ao cliente e ao espaço, enquanto o ServicoReservas
// é responsável pela propriedade e destruição do objeto Reserva.
class Reserva {
public:
    static const int MAX_RESERVAS = 500;
    // Alias mantido para compatibilidade com codigo anterior; o limite agora e do historico,
    // nao de uma lista estatica global de reservas ativas.
    static const int MAX_ATIVAS = MAX_RESERVAS;

    // O id e gerado automaticamente. O valor e calculado na criacao (com o cupom, se houver).
    // A reserva e registrada no historico do cliente; o ServicoReservas e seu proprietario.

    Reserva(Cliente* cliente, Quadra* quadra, const std::string& dataReserva, int horarioInicio,
            int duracao, int descontoPercentual = 0);
    ~Reserva();

    int getId() const;
    const Cliente* getCliente() const;
    const Quadra* getQuadra() const;
    int getQuadraId() const;
    std::string getNomeQuadra() const;
    bool temReembolsoPendente() const;
    std::string getDataReserva() const;
    int getHorarioInicio() const;
    int getDuracaoHoras() const;
    int getHorarioFim() const;
    double getValorTotal() const;
    int getDesconto() const;

    // Estados: Confirmada -> Concluida, Cancelada ou Falta.
    // Sair de "Confirmada" tira a reserva da lista de ativas.
    StatusReserva getStatus() const;
    std::string getStatusTexto() const;
    bool estaAtiva() const;
    double getReembolso() const;

    // Cada reserva concluida pode receber uma unica avaliacao.
    bool foiAvaliada() const;

    // Conflito de horario com outra reserva (mesma data e horarios que se sobrepoem).
    // Compara so data e horario: nao olha a quadra nem o status das reservas.

    bool temConflitoComOutraReserva(const Reserva& outra) const;
    // Conflito com um pedido de reserva (so reservas confirmadas ocupam o horario).
    bool conflitaCom(int quadraId, const std::string& data, int inicio, int duracao) const;

private:
    friend class ServicoReservas;
    friend class ServicoAvaliacoes;

    // Os servicos controlam as transicoes de estado; o usuario so consulta a reserva.
    Cliente* getCliente();
    Quadra* getQuadra();
    void cancelarPorExclusao();
    void desvincularQuadra();
    void concluir();
    void registrarFalta();
    void cancelarReserva(double reembolso);
    void marcarAvaliada();

    // O ServicoReservas cria a reserva sob std::unique_ptr e transfere sua posse
    // para a Colecao; os historicos de Cliente mantem apenas referencias nao proprietarias.
    Reserva(const Reserva&) = delete;
    Reserva& operator=(const Reserva&) = delete;
    Reserva(Reserva&&) = delete;
    Reserva& operator=(Reserva&&) = delete;

    // Calcula o valor (so o construtor precisa chamar).
    void solicitarCalculoValor();

    int id_;
    Cliente* cliente_;
    Quadra* quadra_;
    int quadraId_;
    std::string nomeQuadra_;
    bool reembolsoPendente_;
    std::string dataReserva_;
    int horarioInicio_;
    int duracao_;
    int desconto_;      // cupom (%) usado nesta reserva
    double valorTotal_; // calculado na criacao, via polimorfismo
    double reembolso_;  // quanto foi devolvido, se foi cancelada
    StatusReserva status_;
    bool avaliada_;

};

#endif
