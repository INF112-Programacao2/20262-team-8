#include "sistema/servicoAvaliacoes.hpp"
#include "sistema/excecoes.hpp"
#include "util/limitesEntrada.hpp"
#include <memory>
#include <utility>
// Construtor da classe ServicoAvaliacoes. Recebe referencias para os servicos de mensagens, reservas, clientes e quadras.
ServicoAvaliacoes::ServicoAvaliacoes(Mensagens& mensagens, ServicoReservas& reservas,
                                     ServicoClientes& clientes, ServicoQuadras& quadras)
    : mensagens_(mensagens), reservas_(reservas), clientes_(clientes), quadras_(quadras) {}

int ServicoAvaliacoes::avaliar(int reservaId, int nota, const std::string& comentario) {
    mensagens_.limpar();
    Reserva* reserva = reservas_.achar(reservaId);
    if (reserva == nullptr) {
        throw ErroNaoEncontrado("Selecione uma reserva concluída.");
    }
    if (reserva->getStatus() != StatusReserva::Concluida) {
        throw ErroEstadoInvalido("Só é possível avaliar reservas concluídas.");
    }
    if (reserva->foiAvaliada()) {
        throw ErroEstadoInvalido("Essa reserva já foi avaliada.");
    }
    if (nota < 1 || nota > 5) {
        throw ErroValidacao("A nota deve ser de 1 a 5.");
    }
    if (comentario.size() > LimitesEntrada::COMENTARIO) {
        throw ErroLimite("O comentário excede 1000 caracteres.");
    }

    Quadra* quadra = reserva->getQuadra();
    if (quadra == nullptr) { throw ErroNaoEncontrado("A quadra desta reserva não está mais cadastrada."); }
    Cliente* cliente = reserva->getCliente();

    std::unique_ptr<Avaliacao> nova = std::make_unique<Avaliacao>(
        reservaId, cliente->getId(), quadra->getId(), nota, comentario);
    const int idNova = nova->getId();
    const bool reclamacao = nova->ehReclamacao();
    avaliacoes_.adicionar(std::move(nova));
    reserva->marcarAvaliada();

    // Cliente insatisfeito (a avaliacao diz se e reclamacao): a quadra recebe
    // uma reclamacao e o cliente pode ganhar um cupom de compensacao.
    if (reclamacao) {
        quadra->adicionarReclamacao();
        if (cliente->getDescontoProximaReserva() == 0) {
            cliente->receberCupom(CUPOM_RECLAMACAO);
            mensagens_.aviso("Cliente insatisfeito: ganhou cupom de " +
                             std::to_string(CUPOM_RECLAMACAO) + "% na próxima reserva.");
        } else {
            mensagens_.aviso("Cliente insatisfeito: já possui um cupom de " +
                             std::to_string(cliente->getDescontoProximaReserva()) +
                             "%; nenhum novo desconto foi concedido.");
        }

        // Muitas reclamacoes colocam a quadra em revisao (fica inativa).
        if (quadra->getReclamacoes() >= RECLAMACOES_PARA_REVISAO && quadra->isAtiva()) {
            quadra->setAtiva(false);
            mensagens_.acrescentarAviso(" A quadra recebeu " +
                                        std::to_string(RECLAMACOES_PARA_REVISAO) +
                                        " reclamações e entrou em revisão (inativa).");
        }
    }
    return idNova;
}
// Avalia uma quadra diretamente (sem reserva). Retorna o id da avaliacao, ou -1 se der erro.
int ServicoAvaliacoes::avaliarQuadra(int clienteId, int quadraId, int nota,
                                      const std::string& comentario) {
    mensagens_.limpar();
    Cliente* cliente = clientes_.achar(clienteId);
    Quadra* quadra = quadras_.achar(quadraId);
    if (cliente == nullptr) {
        throw ErroNaoEncontrado("Identifique-se novamente antes de avaliar uma quadra.");
    }
    if (quadra == nullptr) {
        throw ErroNaoEncontrado("Selecione uma quadra para avaliar.");
    }
    bool clienteVisitouQuadra = false;
    for (int i = 0; i < reservas_.quantidade(); ++i) {
        const Reserva* reserva = reservas_.obter(i);
        const Cliente* clienteReserva = reserva->getCliente();
        if (reserva->getStatus() == StatusReserva::Concluida &&
            reserva->getQuadraId() == quadraId &&
            clienteReserva != nullptr && clienteReserva->getId() == clienteId) {
            clienteVisitouQuadra = true;
            break;
        }
    }
    if (!clienteVisitouQuadra) {
        throw ErroEstadoInvalido("Você só pode avaliar uma quadra após concluir uma reserva nela.");
    }
    if (nota < 1 || nota > 5) {
        throw ErroValidacao("A nota deve ser de 1 a 5.");
    }
    if (comentario.size() > LimitesEntrada::COMENTARIO) {
        throw ErroLimite("O comentário excede 1000 caracteres.");
    }
    for (int i = 0; i < avaliacoes_.tamanho(); ++i) {
        const Avaliacao* existente = avaliacoes_.obter(i);
        if (existente->getClienteId() == clienteId && existente->getQuadraId() == quadraId) {
            throw ErroEstadoInvalido("Você já avaliou esta quadra.");
        }
    }
// Cria a avaliacao e adiciona na colecao.
    std::unique_ptr<Avaliacao> nova = std::make_unique<Avaliacao>(
        -1, clienteId, quadraId, nota, comentario);
    const int idNova = nova->getId();
    const bool reclamacao = nova->ehReclamacao();
    avaliacoes_.adicionar(std::move(nova));
    if (reclamacao) {
        quadra->adicionarReclamacao();
        if (cliente->getDescontoProximaReserva() == 0) {
            cliente->receberCupom(CUPOM_RECLAMACAO);
            mensagens_.aviso("Você recebeu um cupom de " +
                             std::to_string(CUPOM_RECLAMACAO) + "% na próxima reserva.");
        } else {
            mensagens_.aviso("Você já possui um cupom de " +
                             std::to_string(cliente->getDescontoProximaReserva()) +
                             "%; nenhum novo desconto foi concedido.");
        }
        if (quadra->getReclamacoes() >= RECLAMACOES_PARA_REVISAO && quadra->isAtiva()) {
            quadra->setAtiva(false);
            mensagens_.acrescentarAviso(" A quadra entrou em revisão após receber reclamações.");
        }
    }
    return idNova;
}
// Calcula a média das notas de avaliação de uma quadra. Retorna 0 se não houver avaliações.
double ServicoAvaliacoes::mediaDaQuadra(int quadraId) const {
    int soma = 0;
    int quantidade = 0;
    for (int i = 0; i < avaliacoes_.tamanho(); i++) {
        if (avaliacoes_.obter(i)->getQuadraId() == quadraId) {
            soma += avaliacoes_.obter(i)->getNota();
            quantidade++;
        }
    }
    if (quantidade == 0) {
        return 0;
    }
    return (double)soma / quantidade;
}
// Conta quantas avaliacoes existem para uma quadra.
int ServicoAvaliacoes::contarDaQuadra(int quadraId) const {
    int quantidade = 0;
    for (int i = 0; i < avaliacoes_.tamanho(); i++) {
        if (avaliacoes_.obter(i)->getQuadraId() == quadraId) {
            quantidade++;
        }
    }
    return quantidade;
}

// Destaque: media de 4,5 ou mais, com pelo menos 3 avaliacoes.
bool ServicoAvaliacoes::quadraEmDestaque(int quadraId) const {
    return contarDaQuadra(quadraId) >= MIN_AVALIACOES_DESTAQUE &&
           mediaDaQuadra(quadraId) >= MEDIA_DESTAQUE;
}
// Remove todas as avaliacoes de uma quadra (quando ela for removida do sistema).
int ServicoAvaliacoes::removerDaQuadra(int quadraId) {
    int removidas = 0;
    for (int i = avaliacoes_.tamanho() - 1; i >= 0; --i) {
        Avaliacao* avaliacao = avaliacoes_.obter(i);
        if (avaliacao != nullptr && avaliacao->getQuadraId() == quadraId) {
            avaliacoes_.removerPorId(avaliacao->getId());
            ++removidas;
        }
    }
    return removidas;
}
// Remove todas as avaliacoes de um cliente (quando ele for removido do sistema).
int ServicoAvaliacoes::quantidade() const {
    return avaliacoes_.tamanho();
}

Avaliacao* ServicoAvaliacoes::obter(int indice) const {
    return avaliacoes_.obter(indice);
}
