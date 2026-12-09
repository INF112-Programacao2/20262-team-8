#include "sistema/servicoReservas.hpp"
#include "sistema/excecoes.hpp"
#include <memory>
#include <utility>
#include "util/data.hpp"

namespace {
std::string dataIsoParaBrMensagem(const std::string& data) {
    if (data.size() == 10 && data[4] == '-' && data[7] == '-') {
        return data.substr(8, 2) + "/" + data.substr(5, 2) + "/" + data.substr(0, 4);
    }
    return data;
}
}
// Construtor da classe ServicoReservas. Recebe as referencias para Mensagens, Relogio, ServicoClientes e ServicoQuadras.
ServicoReservas::ServicoReservas(Mensagens& mensagens, const Relogio& relogio,
                                 ServicoClientes& clientes, ServicoQuadras& quadras)
    : mensagens_(mensagens),
      relogio_(relogio),
      clientes_(clientes),
      quadras_(quadras),
      manutencao_(nullptr) {}

void ServicoReservas::definirConsultaManutencao(const ConsultaManutencao* consulta) {
    manutencao_ = consulta;
}

// Uma reserva so "aconteceu" se a data dela ja chegou e, sendo a data atual, se a hora de inicio
// ja passou. So nesse caso da para concluir ou registrar falta.
bool ServicoReservas::jaComecou(const Reserva& reserva) const {
    if (reserva.getDataReserva() != relogio_.getData()) {
        return reserva.getDataReserva() < relogio_.getData();
    }
    return reserva.getHorarioInicio() <= relogio_.getHora();
}

std::string ServicoReservas::motivoNaoComecou(const Reserva& reserva) const {
    if (reserva.getDataReserva() > relogio_.getData()) {
        return "Essa reserva ainda não aconteceu (data atual: " +
               dataIsoParaBrMensagem(relogio_.getData()) + ").";
    }
    return "Essa reserva só começa às " + std::to_string(reserva.getHorarioInicio()) +
           "h (agora são " + std::to_string(relogio_.getHora()) + "h).";
}
// Sobrecarga: sem duracao, a reserva dura 1 hora (padrao). Devolve o id ou -1.
int ServicoReservas::criar(int clienteId, int quadraId, const std::string& data,
                           int horarioInicio) {
    return criar(clienteId, quadraId, data, horarioInicio, 1);
}
// Mesma coisa, recebendo os objetos. Devolve nullptr se der erro.
int ServicoReservas::criar(int clienteId, int quadraId, const std::string& data,
                           int horarioInicio, int duracao) {
    mensagens_.limpar();
    Cliente* cliente = clientes_.achar(clienteId);
    if (cliente == nullptr) {
        throw ErroNaoEncontrado("Selecione um cliente.");
    }
    if (cliente->estaBloqueado()) {
        throw ErroEstadoInvalido("Cliente bloqueado por " + std::to_string(Cliente::LIMITE_FALTAS) +
                                 " faltas sem aviso.");
    }
    Quadra* quadra = quadras_.achar(quadraId);
    if (quadra == nullptr) {
        throw ErroNaoEncontrado("Selecione uma quadra.");
    }
    // Primeiro validamos o formato dos dados; so depois, as regras de estado.
    if (!Data::valida(data)) {
        throw ErroValidacao("Data inválida. Use o formato DD/MM/AAAA.");
    }
    if (horarioInicio < 0 || horarioInicio > 23) {
        throw ErroValidacao("Horário de início inválido (0 a 23).");
    }
    if (duracao < 1 || horarioInicio + duracao > 24) {
        throw ErroValidacao("Duração inválida para o horário informado.");
    }
    if (data < relogio_.getData()) {
        throw ErroEstadoInvalido("Essa data já passou (data atual: " +
                                 dataIsoParaBrMensagem(relogio_.getData()) + ").");
    }
    // No próprio dia, também não pode reservar um horário que já começou ou passou.
    if (data == relogio_.getData() && horarioInicio <= relogio_.getHora()) {
        throw ErroEstadoInvalido("Esse horário já passou ou já começou (agora são " +
                        std::to_string(relogio_.getHora()) + "h). Escolha um horário futuro.");
    }
    if (!quadra->isAtiva()) {
        throw ErroEstadoInvalido("A quadra está inativa.");
    }
    if (manutencao_ != nullptr && manutencao_->quadraBloqueadaNaData(quadraId, data)) {
        throw ErroConflito("A quadra está em manutenção nessa data.");
    }
    if (!verificarDisponibilidade(*quadra, data, horarioInicio, duracao)) {
        throw ErroConflito("A quadra já possui uma reserva nesse horário.");
    }
    if (reservas_.tamanho() >= MAX_RESERVAS) {
        throw ErroLimite("Limite de reservas atingido.");
    }

    // O cupom do cliente (se tiver) e usado nesta reserva.
    int desconto = cliente->getDescontoProximaReserva();
    std::unique_ptr<Reserva> nova = std::make_unique<Reserva>(
        cliente, quadra, data, horarioInicio, duracao, desconto);
    const int idNova = nova->getId();
    Reserva* referenciaReserva = nova.get();
    try {
        reservas_.adicionar(std::move(nova));
    } catch (...) {
        // O construtor registrou uma referencia nao proprietaria no Cliente.
        // Se a colecao nao aceitar a transferencia, removemos essa referencia.
        cliente->removerReserva(referenciaReserva);
        throw;
    }

    if (desconto > 0) {
        cliente->setDescontoProximaReserva(0);
        mensagens_.aviso("Cupom de " + std::to_string(desconto) + "% aplicado.");
    }
    return idNova;
}
// Mesma coisa, recebendo os objetos. Devolve nullptr se der erro.
Reserva* ServicoReservas::criar(Cliente& cliente, Quadra& quadra, const std::string& data,
                                int horarioInicio, int duracaoHoras) {
    if (clientes_.achar(cliente.getId()) != &cliente ||
        quadras_.achar(quadra.getId()) != &quadra) {
        mensagens_.limpar();
        throw ErroNaoEncontrado("Cliente ou quadra não cadastrados neste sistema.");
    }
    int id = criar(cliente.getId(), quadra.getId(), data, horarioInicio, duracaoHoras);
    if (id == -1) {
        return nullptr;
    }
    return achar(id);
}
// Devolve o valor reembolsado (ou -1 se deu erro).
double ServicoReservas::cancelar(int reservaId) {
    mensagens_.limpar();
    Reserva* reserva = achar(reservaId);
    if (reserva == nullptr) {
        throw ErroNaoEncontrado("Selecione uma reserva.");
    }
    if (!reserva->estaAtiva()) {
        throw ErroEstadoInvalido("Só é possível cancelar reservas confirmadas.");
    }
    // Reserva que ja comecou (ou ja passou) nao pode mais ser cancelada com reembolso:
    // o gestor deve conclui-la ou registrar a falta.
    if (jaComecou(*reserva)) {
        throw ErroEstadoInvalido("Essa reserva já começou ou já passou: conclua ou registre a falta.");
    }

    // A politica da quadra decide quantos % sao devolvidos (polimorfismo).
    int dias = Data::diferencaEmDias(relogio_.getData(), reserva->getDataReserva());
    if (reserva->getQuadra() == nullptr) {
        throw ErroEstadoInvalido("A quadra desta reserva foi removida; consulte o reembolso registrado.");
    }
    const PoliticaCancelamento* politica = reserva->getQuadra()->getPolitica();
    int percentual = politica->percentualReembolso(dias);
    double reembolso = reserva->getValorTotal() * percentual / 100.0;

    reserva->cancelarReserva(reembolso);
    mensagens_.aviso("Política " + politica->getNome() + ": " + std::to_string(percentual) +
                     "% de reembolso (faltam " + std::to_string(dias) + " dia(s)).");
    return reembolso;
}
// Cancela a reserva recebida. Devolve true se conseguiu, false se nao existe a reserva ou nao esta ativa.
bool ServicoReservas::cancelar(Reserva& reserva) {
    if (achar(reserva.getId()) != &reserva) {
        mensagens_.limpar();
        throw ErroNaoEncontrado("Reserva não cadastrada neste sistema.");
    }
    return cancelar(reserva.getId()) >= 0;
}
// Conclui a reserva recebida. Devolve true se conseguiu, false se nao existe a reserva ou nao esta ativa.
bool ServicoReservas::concluir(int reservaId) {
    mensagens_.limpar();
    Reserva* reserva = achar(reservaId);
    if (reserva == nullptr) {
        throw ErroNaoEncontrado("Selecione uma reserva.");
    }
    if (!reserva->estaAtiva()) {
        throw ErroEstadoInvalido("Só é possível concluir reservas confirmadas.");
    }
    if (!jaComecou(*reserva)) {
        throw ErroValidacao(motivoNaoComecou(*reserva));
    }
    reserva->concluir();
    mensagens_.aviso("O cliente já pode avaliar a quadra.");
    return true;
}
// Registra falta na reserva recebida. Devolve true se conseguiu, false se nao existe a reserva ou nao esta ativa.
bool ServicoReservas::registrarFalta(int reservaId) {
    mensagens_.limpar();
    Reserva* reserva = achar(reservaId);
    if (reserva == nullptr) {
        throw ErroNaoEncontrado("Selecione uma reserva.");
    }
    if (!reserva->estaAtiva()) {
        throw ErroEstadoInvalido("Só é possível registrar falta em reservas confirmadas.");
    }
    if (!jaComecou(*reserva)) {
        throw ErroValidacao(motivoNaoComecou(*reserva));
    }

    // A falta afeta a reserva E o cliente.
    reserva->registrarFalta();
    Cliente* cliente = reserva->getCliente();
    cliente->registrarFalta();
    mensagens_.aviso(cliente->getNome() + " tem " + std::to_string(cliente->getFaltas()) +
                     " falta(s) sem aviso.");
    if (cliente->estaBloqueado()) {
        mensagens_.acrescentarAviso(" Cliente bloqueado!");
    }
    return true;
}
// Cancela (com reembolso total e cupom para o cliente) as reservas confirmadas da quadra
// que ainda nao comecaram, dentro do periodo.
int ServicoReservas::cancelarNoPeriodo(int quadraId, const std::string& dataInicio,
                                       const std::string& dataFim, int cupomPercentual) {
    int canceladas = 0;
    for (int i = 0; i < reservas_.tamanho(); i++) {
        Reserva* r = reservas_.obter(i);
        // Reservas que ja comecaram/aconteceram nao sao afetadas: cabem ao gestor
        // (concluir ou registrar falta), e nao devem gerar reembolso nem cupom.
        if (r->estaAtiva() && r->getQuadraId() == quadraId && !jaComecou(*r) &&
            r->getDataReserva() >= dataInicio && r->getDataReserva() <= dataFim) {
            r->cancelarReserva(r->getValorTotal());
            r->getCliente()->receberCupom(cupomPercentual);
            canceladas++;
        }
    }
    return canceladas;
}

// Cancela (com reembolso total e preserva histórico) as reservas confirmadas da quadra
int ServicoReservas::prepararExclusaoQuadra(int quadraId) {
    int canceladasComReembolso = 0;
    for (int i = 0; i < reservas_.tamanho(); ++i) {
        Reserva* reserva = reservas_.obter(i);
        if (reserva == nullptr || reserva->getQuadraId() != quadraId) continue;
        if (reserva->estaAtiva()) {
            reserva->cancelarPorExclusao();
            ++canceladasComReembolso;
        }
        // Mantém a reserva e o histórico do cliente, mas elimina o ponteiro
        // para a quadra que será destruída.
        reserva->desvincularQuadra();
    }
    return canceladasComReembolso;
}
// Verifica se a quadra esta disponivel na data e horario informados. Devolve true se estiver disponivel, false se nao.
bool ServicoReservas::verificarDisponibilidade(const Quadra& quadra, const std::string& data,
                                               int horarioInicio, int duracaoHoras) const {
    if (!Data::valida(data) || horarioInicio < 0 || horarioInicio > 23 || duracaoHoras < 1 ||
        horarioInicio + duracaoHoras > 24) {
        return false;
    }
    for (int i = 0; i < reservas_.tamanho(); i++) {
        if (reservas_.obter(i)->conflitaCom(quadra.getId(), data, horarioInicio, duracaoHoras)) {
            return false;
        }
    }
    return true;
}

Reserva* ServicoReservas::achar(int id) const {
    return reservas_.buscarPorId(id);
}

int ServicoReservas::quantidade() const {
    return reservas_.tamanho();
}

Reserva* ServicoReservas::obter(int indice) const {
    return reservas_.obter(indice);
}

// A lista de reservas ativas pertence a este servico/sistema, nao a classe Reserva.
int ServicoReservas::contarAtivas() const {
    int total = 0;
    for (int i = 0; i < reservas_.tamanho(); ++i) {
        const Reserva* reserva = reservas_.obter(i);
        if (reserva != nullptr && reserva->estaAtiva()) ++total;
    }
    return total;
}

Reserva* ServicoReservas::obterAtiva(int indice) const {
    if (indice < 0) return nullptr;
    int atual = 0;
    for (int i = 0; i < reservas_.tamanho(); ++i) {
        Reserva* reserva = reservas_.obter(i);
        if (reserva != nullptr && reserva->estaAtiva()) {
            if (atual == indice) return reserva;
            ++atual;
        }
    }
    return nullptr;
}