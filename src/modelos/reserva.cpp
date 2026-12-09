#include "modelos/reserva.hpp"
#include "util/geradorId.hpp"

// Dois intervalos [ini, fim) se sobrepoem quando cada um comeca antes de o outro terminar.
static bool intervalosSeSobrepoem(int inicioA, int fimA, int inicioB, int fimB) {
    return inicioA < fimB && inicioB < fimA;
}
// Construtor da classe Reserva. Recebe o cliente, a quadra, a data da reserva, o horario de inicio, a duracao e o percentual de desconto.
Reserva::Reserva(Cliente* cliente, Quadra* quadra, const std::string& dataReserva,
                 int horarioInicio, int duracao, int descontoPercentual) {
    id_ = proximoId<Reserva>();
    cliente_ = cliente;
    quadra_ = quadra;
    quadraId_ = quadra != nullptr ? quadra->getId() : -1;
    nomeQuadra_ = quadra != nullptr ? quadra->getNome() : "Quadra removida";
    reembolsoPendente_ = false;
    dataReserva_ = dataReserva;
    horarioInicio_ = horarioInicio;
    duracao_ = duracao;
    desconto_ = descontoPercentual;
    reembolso_ = 0;
    status_ = StatusReserva::Confirmada;
    avaliada_ = false;
    valorTotal_ = 0;

    solicitarCalculoValor();
    if (cliente_ != nullptr) {
        cliente_->adicionarReserva(this);
    }
}

Reserva::~Reserva() = default;

// Polimorfismo: o C++ escolhe a versao da subclasse real da quadra.
void Reserva::solicitarCalculoValor() {
    if (quadra_ != nullptr) {
        double valorSemDesconto = quadra_->calcularValorReserva(duracao_, horarioInicio_);
        valorTotal_ = valorSemDesconto * (100 - desconto_) / 100.0;
    } else {
        valorTotal_ = 0.0;
    }
}

int Reserva::getId() const {
    return id_;
}

Cliente* Reserva::getCliente() { return cliente_; }

const Cliente* Reserva::getCliente() const { return cliente_; }

Quadra* Reserva::getQuadra() { return quadra_; }

const Quadra* Reserva::getQuadra() const { return quadra_; }

int Reserva::getQuadraId() const { return quadraId_; }

std::string Reserva::getNomeQuadra() const {
    return quadra_ != nullptr ? quadra_->getNome() : nomeQuadra_;
}

bool Reserva::temReembolsoPendente() const { return reembolsoPendente_; }

void Reserva::cancelarPorExclusao() {
    if (status_ == StatusReserva::Confirmada) {
        cancelarReserva(valorTotal_);
        reembolsoPendente_ = true;
    }
}

void Reserva::desvincularQuadra() {
    if (quadra_ != nullptr) {
        nomeQuadra_ = quadra_->getNome();
        quadra_ = nullptr;
    }
}

std::string Reserva::getDataReserva() const {
    return dataReserva_;
}

int Reserva::getHorarioInicio() const {
    return horarioInicio_;
}

int Reserva::getDuracaoHoras() const {
    return duracao_;
}

int Reserva::getHorarioFim() const {
    return horarioInicio_ + duracao_;
}

double Reserva::getValorTotal() const {
    return valorTotal_;
}

int Reserva::getDesconto() const {
    return desconto_;
}

StatusReserva Reserva::getStatus() const {
    return status_;
}

std::string Reserva::getStatusTexto() const {
    if (status_ == StatusReserva::Concluida) {
        return "Concluída";
    }
    if (status_ == StatusReserva::Cancelada) {
        return "Cancelada";
    }
    if (status_ == StatusReserva::Falta) {
        return "Falta";
    }
    return "Confirmada";
}

bool Reserva::estaAtiva() const {
    return status_ == StatusReserva::Confirmada;
}

void Reserva::concluir() {
    if (estaAtiva()) status_ = StatusReserva::Concluida;
}

void Reserva::registrarFalta() {
    if (estaAtiva()) status_ = StatusReserva::Falta;
}

void Reserva::cancelarReserva(double reembolso) {
    if (!estaAtiva()) return;
    status_ = StatusReserva::Cancelada;
    reembolso_ = reembolso;
}

double Reserva::getReembolso() const {
    return reembolso_;
}

bool Reserva::foiAvaliada() const {
    return avaliada_;
}

void Reserva::marcarAvaliada() {
    avaliada_ = true;
}
// Retorna true se a reserva conflita com outra reserva (mesma quadra, mesma data e horarios sobrepostos), false caso contrario.
bool Reserva::temConflitoComOutraReserva(const Reserva& outra) const {
    if (dataReserva_ != outra.dataReserva_) {
        return false;
    }
    return intervalosSeSobrepoem(horarioInicio_, getHorarioFim(), outra.horarioInicio_,
                                 outra.getHorarioFim());
}
// Retorna true se a reserva conflita com um pedido de reserva (mesma quadra, mesma data e horarios sobrepostos), false caso contrario.
bool Reserva::conflitaCom(int quadraId, const std::string& data, int inicio, int duracao) const {
    if (!estaAtiva() || quadra_ == nullptr || quadra_->getId() != quadraId ||
        dataReserva_ != data) {
        return false;
    }
    return intervalosSeSobrepoem(horarioInicio_, getHorarioFim(), inicio, inicio + duracao);
}

