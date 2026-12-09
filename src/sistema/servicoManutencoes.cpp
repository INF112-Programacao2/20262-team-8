#include "sistema/servicoManutencoes.hpp"
#include "sistema/excecoes.hpp"
#include "util/limitesEntrada.hpp"
#include <memory>
#include <utility>
#include "util/data.hpp"

ServicoManutencoes::ServicoManutencoes(Mensagens& mensagens, const Relogio& relogio,
                                       ServicoQuadras& quadras, ServicoReservas& reservas)
    : mensagens_(mensagens), relogio_(relogio), quadras_(quadras), reservas_(reservas) {}
// Registra uma manutencao para a quadra informada, com as datas e motivo. Retorna o id da manutencao, ou -1 se der erro.
int ServicoManutencoes::registrar(int quadraId, const std::string& dataInicio,
                                  const std::string& dataFim, const std::string& motivo) {
    mensagens_.limpar();
    if (quadras_.achar(quadraId) == nullptr) {
        throw ErroNaoEncontrado("Selecione uma quadra.");
    }
    if (!Data::valida(dataInicio) || !Data::valida(dataFim)) {
        throw ErroValidacao("Datas inválidas. Use o formato DD/MM/AAAA.");
    }
    if (dataFim < dataInicio) {
        throw ErroValidacao("A data final não pode ser antes da data inicial.");
    }
    if (dataFim < relogio_.getData()) {
        throw ErroEstadoInvalido("O período de manutenção já terminou (data atual: " +
                                 Data::paraBR(relogio_.getData()) + ").");
    }
    if (motivo.empty()) {
        throw ErroValidacao("Informe o motivo da manutenção.");
    }
    if (motivo.size() > LimitesEntrada::MOTIVO_MANUTENCAO) {
        throw ErroLimite("O motivo da manutenção excede 240 caracteres.");
    }

    std::unique_ptr<Manutencao> nova = std::make_unique<Manutencao>(
        quadraId, dataInicio, dataFim, motivo);
    const int idNova = nova->getId();
    manutencoes_.adicionar(std::move(nova));

    // A quadra quebrada afeta as reservas ja marcadas nesse periodo:
    // elas sao canceladas com reembolso total e o cliente ganha um cupom.
    int canceladas = reservas_.cancelarNoPeriodo(quadraId, dataInicio, dataFim, CUPOM_CANCELAMENTO);

    if (canceladas > 0) {
        mensagens_.aviso(std::to_string(canceladas) +
                         " reserva(s) cancelada(s) com reembolso total; os clientes ganharam cupom de " +
                         std::to_string(CUPOM_CANCELAMENTO) + "%.");
    } else {
        mensagens_.aviso("Nenhuma reserva foi afetada.");
    }
    return idNova;
}
// Retorna true se a manutencao estiver aberta, false caso contrario.
bool ServicoManutencoes::encerrar(int manutencaoId) {
    mensagens_.limpar();
    Manutencao* manutencao = manutencoes_.buscarPorId(manutencaoId);
    if (manutencao == nullptr) {
        throw ErroNaoEncontrado("Selecione uma manutenção.");
    }
    if (!manutencao->estaAberta()) {
        throw ErroEstadoInvalido("Essa manutenção já está encerrada.");
    }
    manutencao->encerrar();
    return true;
}
// Retorna true se a quadra estiver em manutencao (ha manutencao aberta que ainda nao terminou), false caso contrario.
bool ServicoManutencoes::quadraEmManutencao(int quadraId) const {
    for (int i = 0; i < manutencoes_.tamanho(); i++) {
        Manutencao* m = manutencoes_.obter(i);
        if (m->getQuadraId() == quadraId && m->estaAberta() &&
            m->getDataFim() >= relogio_.getData()) {
            return true;
        }
    }
    return false;
}
// ConsultaManutencao: retorna true se alguma manutencao cobre essa data nessa quadra, false caso contrario.
bool ServicoManutencoes::quadraBloqueadaNaData(int quadraId, const std::string& data) const {
    for (int i = 0; i < manutencoes_.tamanho(); i++) {
        Manutencao* m = manutencoes_.obter(i);
        if (m->getQuadraId() == quadraId && m->cobreData(data)) {
            return true;
        }
    }
    return false;
}
// Remove todas as manutencoes de uma quadra (quando ela for removida do sistema). Retorna quantas foram removidas.
int ServicoManutencoes::removerDaQuadra(int quadraId) {
    int removidas = 0;
    for (int i = manutencoes_.tamanho() - 1; i >= 0; --i) {
        Manutencao* manutencao = manutencoes_.obter(i);
        if (manutencao != nullptr && manutencao->getQuadraId() == quadraId) {
            manutencoes_.removerPorId(manutencao->getId());
            ++removidas;
        }
    }
    return removidas;
}

int ServicoManutencoes::quantidade() const {
    return manutencoes_.tamanho();
}

Manutencao* ServicoManutencoes::obter(int indice) const {
    return manutencoes_.obter(indice);
}