#include "sistema/sistemagestao.hpp"
#include "modelos/cliente.hpp"
#include "modelos/quadra.hpp"
#include "modelos/reserva.hpp"
#include "enums/Categoria.hpp"
#include "enums/TipoEstrategia.hpp"
#include "enums/TipoPolitica.hpp"
#include "enums/TipoQuadra.hpp"
#include "sistema/processadorLote.hpp"

#include <cassert>
#include <cmath>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

const TipoQuadra TIPOS_FUTEBOL[] = {TipoQuadra::Futebol};

class DiretorioTemporario {
public:
    DiretorioTemporario() {
        const auto identificador =
            std::chrono::steady_clock::now().time_since_epoch().count();
        caminho_ = std::filesystem::temp_directory_path() /
                   ("reservas-testes-cli-" + std::to_string(identificador));
        std::filesystem::create_directories(caminho_);
    }

    ~DiretorioTemporario() {
        std::error_code erro;
        std::filesystem::remove_all(caminho_, erro);
    }

    std::filesystem::path arquivo(const std::string& nome) const {
        return caminho_ / nome;
    }

private:
    std::filesystem::path caminho_;
};

void gravarArquivo(const std::filesystem::path& caminho, const std::string& conteudo) {
    std::ofstream arquivo(caminho);
    assert(arquivo.is_open());
    arquivo << conteudo;
    assert(arquivo.good());
}

std::string lerArquivo(const std::filesystem::path& caminho) {
    std::ifstream arquivo(caminho);
    assert(arquivo.is_open());
    return std::string(std::istreambuf_iterator<char>(arquivo),
                       std::istreambuf_iterator<char>());
}

// A fachada nao lanca excecoes: quando algo da errado devolve -1 e guarda a mensagem
// em getUltimoErro(). Este apoio confere as duas coisas.
void deveRejeitarReserva(SistemaGestao& sistema, int clienteId, int quadraId,
                         const std::string& data, int inicio, int duracao) {
    assert(sistema.criarReserva(clienteId, quadraId, data, inicio, duracao) == -1);
    assert(!sistema.getUltimoErro().empty());
}

void testaReservasEAvaliaDisponibilidade() {
    SistemaGestao sistema;
    assert(sistema.definirDataHoje("2027-02-27"));
    const int clienteId = sistema.cadastrarCliente("Ana", "ana@example.com");
    const int quadraId = sistema.cadastrarQuadra(
        "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    const int outraQuadraId = sistema.cadastrarQuadra(
        "Secundaria", "Centro", 80.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    const Quadra* quadra = sistema.buscarQuadra(quadraId);
    const Quadra* outraQuadra = sistema.buscarQuadra(outraQuadraId);
    const Cliente* cliente = sistema.buscarCliente(clienteId);

    const int reservaId = sistema.criarReserva(clienteId, quadraId, "2027-02-28", 17, 2);
    assert(reservaId > 0);
    const Reserva* reserva = sistema.buscarReserva(reservaId);
    assert(reserva->getValorTotal() == 200.0);
    assert(sistema.contarReservasAtivas() == 1);
    assert(!sistema.verificarDisponibilidade(*quadra, "2027-02-28", 18, 1));
    assert(sistema.verificarDisponibilidade(*quadra, "2027-02-28", 19, 1));
    assert(sistema.verificarDisponibilidade(*outraQuadra, "2027-02-28", 17, 2));

    assert(sistema.criarReserva(clienteId, outraQuadraId, "2027-02-28", 17, 2) > 0);
    assert(sistema.contarReservasAtivas() == 2);

    // Cancelar devolve o valor reembolsado (Flexivel: 100% com 1 dia de antecedencia).
    assert(sistema.cancelarReserva(reservaId) == 200.0);
    assert(reserva->getStatus() == StatusReserva::Cancelada);
    assert(reserva->getReembolso() == 200.0);
    assert(sistema.contarReservasAtivas() == 1);
    assert(sistema.verificarDisponibilidade(*quadra, "2027-02-28", 17, 2));
    assert(sistema.cancelarReserva(reservaId) < 0);
    assert(cliente->getQtdReservas() == 2);

    deveRejeitarReserva(sistema, clienteId, quadraId, "2027-02-29", 17, 1);
    deveRejeitarReserva(sistema, clienteId, quadraId, "2027-02-28", 23, 2);
    deveRejeitarReserva(sistema, clienteId, quadraId, "2027-02-28", 17, 0);
    deveRejeitarReserva(sistema, clienteId, 9999, "2027-02-28", 17, 1);
    deveRejeitarReserva(sistema, 9999, quadraId, "2027-02-28", 17, 1);
}

void testaCadastroDeClientesPelaFachada() {
    SistemaGestao sistema;
    const int id = sistema.cadastrarCliente("Ana", "ana@example.com");

    assert(id > 0);
    assert(sistema.getQtdClientes() == 1);
    assert(sistema.getCliente(0) != nullptr);
    assert(sistema.getCliente(0)->getId() == id);
    assert(sistema.buscarCliente(id) == sistema.getCliente(0));
    assert(sistema.getCliente(-1) == nullptr);
    assert(sistema.getCliente(1) == nullptr);

    assert(sistema.cadastrarCliente("", "x@example.com") == -1);
    assert(sistema.cadastrarCliente("Bruno", "") == -1);
    assert(sistema.cadastrarCliente("Bruno", "sem-arroba") == -1);
    assert(!sistema.getUltimoErro().empty());
    assert(sistema.getQtdClientes() == 1);
}

void testaCadastroDeQuadrasPelaFachada() {
    SistemaGestao sistema;
    const int clienteId = sistema.cadastrarCliente("Ana", "ana@example.com");
    const int id = sistema.cadastrarQuadra(
        "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    assert(sistema.definirDataHoje("2027-02-27"));
    assert(sistema.definirEstrategiaQuadra(id, TipoEstrategia::Pico));

    assert(sistema.getQtdQuadras() == 1);
    assert(sistema.getCliente(0)->getId() == clienteId);
    assert(sistema.getQuadra(0) != nullptr);
    assert(sistema.getQuadra(0)->getId() == id);
    assert(sistema.getQuadra(0)->getEstrategia()->getNome() == "Horário de pico");
    assert(sistema.getQuadra(0)->calcularValorReserva(2, 18) == 240.0);
    assert(sistema.getQuadra(-1) == nullptr);
    assert(sistema.getQuadra(1) == nullptr);

    const int reservaId = sistema.criarReserva(clienteId, id, "2027-02-28", 18, 2);
    assert(reservaId > 0);
    assert(sistema.buscarReserva(reservaId)->getValorTotal() == 240.0);

    // Dados invalidos nao cadastram nada.
    assert(sistema.cadastrarQuadra("", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1) == -1);
    assert(sistema.cadastrarQuadra("X", "", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1) == -1);
    assert(sistema.cadastrarQuadra("X", "Centro", 0.0, Categoria::Simples, TIPOS_FUTEBOL, 1) == -1);
    assert(sistema.cadastrarQuadra("X", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 0) == -1);
    assert(sistema.getQtdQuadras() == 1);
}

void testaCategoriasEAdicionaisDePreco() {
    SistemaGestao sistema;
    assert(sistema.definirDataHoje("2027-02-27"));

    sistema.cadastrarQuadra("Simples", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    sistema.cadastrarQuadra("Coberta", "Centro", 100.0, Categoria::Coberta, TIPOS_FUTEBOL, 1);
    sistema.cadastrarQuadra("Iluminada", "Centro", 100.0, Categoria::Iluminada, TIPOS_FUTEBOL, 1);
    const int premiumId = sistema.cadastrarQuadra(
        "Premium", "Centro", 100.0, Categoria::Premium, TIPOS_FUTEBOL, 1);
    assert(sistema.definirEstrategiaQuadra(premiumId, TipoEstrategia::Mensalista));

    assert(sistema.getQuadra(0)->getCategoria() == "Simples");
    assert(sistema.getQuadra(1)->getCategoria() == "Coberta (+15%)");
    assert(sistema.getQuadra(2)->getCategoria() == "Iluminada (+R$ 10/h após 18h)");
    assert(sistema.getQuadra(3)->getCategoria() == "Premium (coberta + iluminada)");
    assert(std::abs(sistema.getQuadra(0)->calcularValorReserva(2, 17) - 200.0) < 1e-9);
    assert(std::abs(sistema.getQuadra(1)->calcularValorReserva(2, 17) - 230.0) < 1e-9);
    assert(std::abs(sistema.getQuadra(2)->calcularValorReserva(2, 17) - 210.0) < 1e-9);
    assert(sistema.getQuadra(3)->getEstrategia()->getNome() == "Mensalista");
    assert(std::abs(sistema.getQuadra(3)->calcularValorReserva(2, 17) - 205.5) < 1e-9);
}

void testaPoliticasDeReembolso() {
    SistemaGestao sistema;
    assert(sistema.definirDataHoje("2024-02-28"));
    assert(sistema.definirHoraAgora(0));
    const int clienteId = sistema.cadastrarCliente("Ana", "ana@example.com");

    sistema.cadastrarQuadra("Flexivel", "Centro", 100.0, Categoria::Simples,
                            TIPOS_FUTEBOL, 1, TipoPolitica::Flexivel);
    sistema.cadastrarQuadra("Moderada", "Centro", 100.0, Categoria::Simples,
                            TIPOS_FUTEBOL, 1, TipoPolitica::Moderada);
    sistema.cadastrarQuadra("Rigida", "Centro", 100.0, Categoria::Simples,
                            TIPOS_FUTEBOL, 1, TipoPolitica::Rigida);

    assert(sistema.getQuadra(0)->getPolitica()->getNome() == "Flexível");
    assert(sistema.getQuadra(1)->getPolitica()->getNome() == "Moderada");
    assert(sistema.getQuadra(2)->getPolitica()->getNome() == "Rígida");

    auto cancelarEVerificar = [&](int indiceQuadra, const std::string& data,
                                  int inicio, double reembolsoEsperado) {
        const int quadraId = sistema.getQuadra(indiceQuadra)->getId();
        const int reservaId = sistema.criarReserva(clienteId, quadraId, data, inicio, 1);
        assert(reservaId > 0);
        const Reserva* reserva = sistema.buscarReserva(reservaId);
        assert(reserva->getReembolso() == 0.0);
        const double reembolso = sistema.cancelarReserva(reservaId);
        assert(std::abs(reembolso - reembolsoEsperado) < 1e-9);
        assert(reserva->getStatus() == StatusReserva::Cancelada);
        assert(std::abs(reserva->getReembolso() - reembolsoEsperado) < 1e-9);
    };

    // Flexivel: 100% a partir de 1 dia antes; 50% no mesmo dia.
    cancelarEVerificar(0, "2024-02-28", 10, 50.0);
    cancelarEVerificar(0, "2024-02-29", 10, 100.0);
    // Moderada: 100% a partir de 3 dias; 50% com 1 ou 2 dias; 0% no mesmo dia.
    cancelarEVerificar(1, "2024-02-28", 11, 0.0);
    cancelarEVerificar(1, "2024-02-29", 11, 50.0);
    cancelarEVerificar(1, "2024-03-01", 11, 50.0);
    cancelarEVerificar(1, "2024-03-02", 11, 100.0);
    // Rigida: 50% a partir de 7 dias; 0% com menos antecedencia.
    cancelarEVerificar(2, "2024-03-05", 12, 0.0);
    cancelarEVerificar(2, "2024-03-06", 12, 50.0);

    // Reserva de um dia anterior a hoje nao pode ser cancelada.
    const int quadraId = sistema.getQuadra(0)->getId();
    const int passadaId = sistema.criarReserva(clienteId, quadraId, "2024-03-07", 13, 1);
    assert(passadaId > 0);
    assert(sistema.definirDataHoje("2024-03-08"));
    assert(sistema.cancelarReserva(passadaId) < 0);
    assert(sistema.buscarReserva(passadaId)->estaAtiva());
}

void testaReservasPertencemAoServico() {
    assert(Reserva::contarReservasAtivas() == 0);

    {
        SistemaGestao primeiro;
        assert(primeiro.definirDataHoje("2027-02-27"));
        const int cliente1 = primeiro.cadastrarCliente("Ana", "ana@example.com");
        const int quadra1 = primeiro.cadastrarQuadra(
            "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
        const int reservaPrimeiro = primeiro.criarReserva(cliente1, quadra1, "2027-02-28", 17, 2);
        assert(reservaPrimeiro > 0);
        assert(Reserva::contarReservasAtivas() == 1);

        {
            SistemaGestao segundo;
            assert(segundo.definirDataHoje("2027-02-27"));
            const int cliente2 = segundo.cadastrarCliente("Ana", "ana@example.com");
            const int quadra2 = segundo.cadastrarQuadra(
                "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
            const int reservaSegundo = segundo.criarReserva(cliente2, quadra2, "2027-02-28", 17, 2);
            assert(reservaSegundo > 0);
            assert(Reserva::contarReservasAtivas() == 2);

            // Cada servico so enxerga as reservas que ele mesmo criou.
            assert(primeiro.buscarReserva(reservaSegundo) == nullptr);
            assert(primeiro.cancelarReserva(reservaSegundo) < 0);
            assert(segundo.cancelarReserva(reservaSegundo) >= 0);
            assert(Reserva::contarReservasAtivas() == 1);
            assert(primeiro.buscarReserva(reservaPrimeiro)->estaAtiva());
        }

        // O segundo sistema foi destruido junto com as reservas dele.
        assert(primeiro.contarReservasAtivas() == 1);
        assert(primeiro.getReservaAtiva(0)->getId() == reservaPrimeiro);
        assert(primeiro.getCliente(0)->getQtdReservas() == 1);
    }

    // Ao destruir o sistema, ele libera tudo o que criou.
    assert(Reserva::contarReservasAtivas() == 0);
}

void testaEstadosDeReservaEHorario() {
    SistemaGestao sistema;
    const int clienteId = sistema.cadastrarCliente("Ana", "ana@example.com");
    const int quadraId = sistema.cadastrarQuadra(
        "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);

    assert(sistema.definirDataHoje("2027-02-27"));
    assert(sistema.definirHoraAgora(10));
    assert(!sistema.definirDataHoje("2027-02-29"));
    assert(!sistema.definirHoraAgora(24));
    assert(sistema.getDataHoje() == "2027-02-27");
    assert(sistema.getHoraAgora() == 10);
    deveRejeitarReserva(sistema, clienteId, quadraId, "2027-02-26", 11, 1);

    const int reservaId = sistema.criarReserva(clienteId, quadraId, "2027-02-27", 11, 1);
    assert(reservaId > 0);
    const Reserva* reserva = sistema.buscarReserva(reservaId);
    assert(reserva->getStatus() == StatusReserva::Confirmada);
    assert(reserva->getStatusTexto() == "Confirmada");
    assert(reserva->getHorarioFim() == 12);
    assert(!sistema.concluirReserva(reservaId));
    assert(!sistema.registrarFalta(reservaId));

    assert(sistema.definirHoraAgora(11));
    assert(sistema.concluirReserva(reservaId));
    assert(reserva->getStatus() == StatusReserva::Concluida);
    assert(reserva->getStatusTexto() == "Concluída");
    assert(!reserva->estaAtiva());
    assert(!sistema.concluirReserva(reservaId));
    assert(sistema.cancelarReserva(reservaId) < 0);
}

void testaFaltasBloqueiamCliente() {
    SistemaGestao sistema;
    const int clienteId = sistema.cadastrarCliente("Bruno", "bruno@example.com");
    const int quadraId = sistema.cadastrarQuadra(
        "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    const Cliente* cliente = sistema.buscarCliente(clienteId);

    for (int dia = 1; dia <= 3; ++dia) {
        const std::string data = "2027-03-0" + std::to_string(dia);
        assert(sistema.definirDataHoje(data));
        assert(sistema.definirHoraAgora(0));
        const int reservaId = sistema.criarReserva(clienteId, quadraId, data, 10, 1);
        assert(reservaId > 0);
        assert(sistema.definirHoraAgora(10));
        assert(sistema.registrarFalta(reservaId));
        const Reserva* reserva = sistema.buscarReserva(reservaId);
        assert(reserva->getStatus() == StatusReserva::Falta);
        assert(reserva->getStatusTexto() == "Falta");
        assert(!reserva->estaAtiva());
        assert(cliente->getFaltas() == dia);
    }

    assert(cliente->estaBloqueado());
    assert(sistema.definirDataHoje("2027-03-04"));
    assert(sistema.definirHoraAgora(0));
    deveRejeitarReserva(sistema, clienteId, quadraId, "2027-03-04", 10, 1);

    assert(sistema.desbloquearCliente(clienteId));
    assert(!cliente->estaBloqueado());
    assert(cliente->getFaltas() == 0);
    assert(sistema.criarReserva(clienteId, quadraId, "2027-03-04", 10, 1) > 0);
}

void testaAvaliacoesEReclamacoes() {
    SistemaGestao sistema;
    assert(sistema.definirDataHoje("2027-01-01"));
    assert(sistema.definirHoraAgora(0));
    const int cliente1Id = sistema.cadastrarCliente("Ana", "ana@example.com");
    const int cliente2Id = sistema.cadastrarCliente("Bruno", "bruno@example.com");
    const int cliente3Id = sistema.cadastrarCliente("Carla", "carla@example.com");
    const int quadraDestaqueId = sistema.cadastrarQuadra(
        "Destaque", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    const int quadraReclamacaoId = sistema.cadastrarQuadra(
        "Em revisao", "Bairro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    const Quadra* quadraReclamacao = sistema.buscarQuadra(quadraReclamacaoId);
    const Cliente* cliente1 = sistema.buscarCliente(cliente1Id);
    const Cliente* cliente2 = sistema.buscarCliente(cliente2Id);

    // Cria uma reserva na data, avanca a hora e conclui. Devolve o id da reserva.
    auto concluirReservaDoDia = [&](int clienteId, int quadraId,
                                    const std::string& data, int hora) {
        assert(sistema.definirDataHoje(data));
        assert(sistema.definirHoraAgora(0));
        const int reservaId = sistema.criarReserva(clienteId, quadraId, data, hora, 1);
        assert(reservaId > 0);
        assert(sistema.definirHoraAgora(hora));
        assert(sistema.concluirReserva(reservaId));
        return reservaId;
    };

    const int pendenteId = sistema.criarReserva(cliente1Id, quadraDestaqueId, "2027-01-01", 11, 1);
    assert(pendenteId > 0);
    assert(sistema.avaliarReserva(pendenteId, 5, "Ainda nao concluida") == -1);
    assert(sistema.cancelarReserva(pendenteId) >= 0);

    const int primeiroDestaque = concluirReservaDoDia(cliente1Id, quadraDestaqueId, "2027-01-01", 10);
    assert(sistema.avaliarReserva(primeiroDestaque, 6, "Nota invalida") == -1);
    assert(sistema.avaliarReserva(primeiroDestaque, 5, "Excelente") > 0);
    assert(sistema.avaliarReserva(primeiroDestaque, 5, "Duplicada") == -1);

    const int segundoDestaque = concluirReservaDoDia(cliente2Id, quadraDestaqueId, "2027-01-02", 10);
    assert(sistema.avaliarReserva(segundoDestaque, 4, "Muito bom") > 0);
    const int terceiroDestaque = concluirReservaDoDia(cliente3Id, quadraDestaqueId, "2027-01-03", 10);
    assert(sistema.avaliarReserva(terceiroDestaque, 5, "Excelente") > 0);

    assert(sistema.getQtdAvaliacoes() == 3);
    assert(sistema.getAvaliacao(0)->getReservaId() == primeiroDestaque);
    assert(sistema.getAvaliacao(-1) == nullptr);
    assert(sistema.getAvaliacao(3) == nullptr);
    assert(sistema.contarAvaliacoesDaQuadra(quadraDestaqueId) == 3);
    assert(std::abs(sistema.mediaDaQuadra(quadraDestaqueId) - (14.0 / 3.0)) < 1e-9);
    assert(sistema.quadraEmDestaque(quadraDestaqueId));

    const int primeiraReclamacao = concluirReservaDoDia(cliente1Id, quadraReclamacaoId, "2027-01-04", 10);
    assert(sistema.avaliarReserva(primeiraReclamacao, 1, "Ruim") > 0);
    assert(cliente1->getDescontoProximaReserva() == 15);
    assert(quadraReclamacao->getReclamacoes() == 1);

    assert(sistema.definirDataHoje("2027-01-05"));
    assert(sistema.definirHoraAgora(0));
    const int comCupomId = sistema.criarReserva(cliente1Id, quadraDestaqueId, "2027-01-05", 12, 1);
    assert(comCupomId > 0);
    const Reserva* reservaComCupom = sistema.buscarReserva(comCupomId);
    assert(reservaComCupom->getDesconto() == 15);
    assert(reservaComCupom->getValorTotal() == 85.0);
    assert(cliente1->getDescontoProximaReserva() == 0);

    const int segundaReclamacao = concluirReservaDoDia(cliente2Id, quadraReclamacaoId, "2027-01-05", 10);
    assert(sistema.avaliarReserva(segundaReclamacao, 2, "Ruim") > 0);
    assert(cliente2->getDescontoProximaReserva() == 15);

    const int terceiraReclamacao = concluirReservaDoDia(cliente3Id, quadraReclamacaoId, "2027-01-06", 10);
    assert(sistema.avaliarReserva(terceiraReclamacao, 1, "Ruim") > 0);
    assert(quadraReclamacao->getReclamacoes() == 3);
    assert(!quadraReclamacao->isAtiva());

    // Quadra em revisao (inativa) nao aceita novas reservas.
    deveRejeitarReserva(sistema, cliente2Id, quadraReclamacaoId, "2027-01-07", 10, 1);
}

void testaManutencaoCancelaReservasEBloqueiaPeriodo() {
    SistemaGestao sistema;
    assert(sistema.definirDataHoje("2027-01-01"));
    assert(sistema.definirHoraAgora(0));
    const int anaId = sistema.cadastrarCliente("Ana", "ana@example.com");
    const int brunoId = sistema.cadastrarCliente("Bruno", "bruno@example.com");
    const int quadraId = sistema.cadastrarQuadra(
        "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    const Cliente* ana = sistema.buscarCliente(anaId);
    const Cliente* bruno = sistema.buscarCliente(brunoId);

    const int reservaAnaId = sistema.criarReserva(anaId, quadraId, "2027-01-02", 10, 1);
    const int reservaBrunoId = sistema.criarReserva(brunoId, quadraId, "2027-01-03", 10, 1);
    const int reservaForaId = sistema.criarReserva(anaId, quadraId, "2027-01-04", 10, 1);
    assert(reservaAnaId > 0 && reservaBrunoId > 0 && reservaForaId > 0);
    const Reserva* reservaAna = sistema.buscarReserva(reservaAnaId);
    const Reserva* reservaBruno = sistema.buscarReserva(reservaBrunoId);
    const Reserva* reservaForaDoPeriodo = sistema.buscarReserva(reservaForaId);

    const int manutencaoId = sistema.registrarManutencao(
        quadraId, "2027-01-02", "2027-01-03", "Reparo do piso");
    assert(manutencaoId > 0);
    assert(sistema.getQtdManutencoes() == 1);
    assert(sistema.getManutencao(0)->getId() == manutencaoId);
    assert(sistema.getManutencao(-1) == nullptr);
    assert(sistema.getManutencao(1) == nullptr);
    assert(sistema.getManutencao(0)->estaAberta());
    assert(sistema.quadraEmManutencao(quadraId));

    // As reservas do periodo sao canceladas com reembolso total e cupom de 10%.
    assert(reservaAna->getStatus() == StatusReserva::Cancelada);
    assert(reservaBruno->getStatus() == StatusReserva::Cancelada);
    assert(reservaAna->getReembolso() == reservaAna->getValorTotal());
    assert(reservaBruno->getReembolso() == reservaBruno->getValorTotal());
    assert(ana->getDescontoProximaReserva() == 10);
    assert(bruno->getDescontoProximaReserva() == 10);
    assert(reservaForaDoPeriodo->estaAtiva());

    // Novas reservas ficam bloqueadas nas datas da manutencao.
    deveRejeitarReserva(sistema, brunoId, quadraId, "2027-01-02", 12, 1);
    deveRejeitarReserva(sistema, brunoId, quadraId, "2027-01-03", 12, 1);
    assert(sistema.getUltimoErro().find("manuten") != std::string::npos);

    assert(sistema.registrarManutencao(
        quadraId, "2027-02-30", "2027-03-01", "Data invalida") == -1);
    assert(sistema.registrarManutencao(
        quadraId, "2027-01-04", "2027-01-03", "Periodo invertido") == -1);
    assert(sistema.registrarManutencao(
        -1, "2027-01-02", "2027-01-03", "Quadra inexistente") == -1);
    assert(sistema.registrarManutencao(
        quadraId, "2027-01-02", "2027-01-03", "") == -1);
    assert(sistema.getQtdManutencoes() == 1);
    assert(!sistema.encerrarManutencao(manutencaoId + 1));

    assert(sistema.encerrarManutencao(manutencaoId));
    assert(!sistema.encerrarManutencao(manutencaoId));
    assert(!sistema.quadraEmManutencao(quadraId));
    const int comCupomId = sistema.criarReserva(anaId, quadraId, "2027-01-02", 12, 1);
    assert(comCupomId > 0);
    const Reserva* reservaComCupom = sistema.buscarReserva(comCupomId);
    assert(reservaComCupom->getDesconto() == 10);
    assert(reservaComCupom->getValorTotal() == 90.0);
    assert(ana->getDescontoProximaReserva() == 0);
}

void testaCliEmLoteExecutaFluxoDeReservaEAvaliacao() {
    DiretorioTemporario temporario;
    SistemaGestao sistema;
    assert(sistema.definirDataHoje("2027-01-01"));
    assert(sistema.definirHoraAgora(0));
    const int clienteId = sistema.cadastrarCliente("Ana", "ana@example.com");
    const int quadraId = sistema.cadastrarQuadra(
        "Principal", "Centro", 100.0, Categoria::Simples, TIPOS_FUTEBOL, 1);
    const int reservaSementeId = sistema.criarReserva(
        clienteId, quadraId, "2027-01-02", 8, 1);
    assert(clienteId > 0 && quadraId > 0 && reservaSementeId > 0);

    const int reservaLoteId = reservaSementeId + 1;
    const std::string comandos =
        "# Linhas vazias e comentarios nao contam como comandos.\n"
        "\n"
        "HOJE;2027-01-02\n"
        "HORA;0\n"
        "RESERVA;" + std::to_string(clienteId) + ";" + std::to_string(quadraId) +
        ";2027-01-02;10;2\n"
        "HORA;10\n"
        "CONCLUIR;" + std::to_string(reservaLoteId) + "\n"
        "AVALIAR;" + std::to_string(reservaLoteId) + ";5;Quadra limpa;excelente\n";
    const auto entrada = temporario.arquivo("comandos.txt");
    const auto saida = temporario.arquivo("resultado.txt");
    gravarArquivo(entrada, comandos);

    ProcessadorLote lote(sistema);
    assert(lote.processar(entrada.string(), saida.string()));
    assert(lote.getQtdComandos() == 6);
    assert(lote.getQtdErros() == 0);

    const Reserva* reserva = sistema.buscarReserva(reservaLoteId);
    assert(reserva != nullptr);
    assert(reserva->getStatus() == StatusReserva::Concluida);
    assert(sistema.getQtdAvaliacoes() == 1);
    assert(sistema.getAvaliacao(0)->getReservaId() == reservaLoteId);
    assert(sistema.getAvaliacao(0)->getComentario() == "Quadra limpa;excelente");

    const std::string log = lerArquivo(saida);
    assert(log.find("=== LOG DA SIMULACAO EM LOTE ===") != std::string::npos);
    assert(log.find("Comandos executados: 6") != std::string::npos);
    assert(log.find("Comandos com erro:   0") != std::string::npos);
    assert(log.find("Avaliacao registrada") != std::string::npos);
}

void testaCliEmLoteContinuaAposComandosInvalidos() {
    DiretorioTemporario temporario;
    SistemaGestao sistema;
    const auto entrada = temporario.arquivo("comandos-invalidos.txt");
    const auto saida = temporario.arquivo("resultado.txt");
    gravarArquivo(entrada,
                  "COMANDO_INEXISTENTE\n"
                  "CLIENTE;;email@example.com\n"
                  "CLIENTE;Bruno;bruno@example.com\n"
                  "HOJE;2027-01-01\n");

    ProcessadorLote lote(sistema);
    assert(lote.processar(entrada.string(), saida.string()));
    assert(lote.getQtdComandos() == 4);
    assert(lote.getQtdErros() == 2);
    assert(sistema.getQtdClientes() == 1);
    assert(sistema.getCliente(0)->getNome() == "Bruno");

    const std::string log = lerArquivo(saida);
    assert(log.find("[linha 1] COMANDO_INEXISTENTE") != std::string::npos);
    assert(log.find("[linha 3] CLIENTE;Bruno;bruno@example.com") != std::string::npos);
    assert(log.find("Comandos executados: 4") != std::string::npos);
    assert(log.find("Comandos com erro:   2") != std::string::npos);
}

void testaCliEmLoteInformaFalhasDeArquivos() {
    DiretorioTemporario temporario;
    SistemaGestao sistema;
    ProcessadorLote lote(sistema);

    const auto entradaInexistente = temporario.arquivo("nao-existe.txt");
    const auto saida = temporario.arquivo("resultado.txt");
    assert(!lote.processar(entradaInexistente.string(), saida.string()));
    assert(!lote.getErro().empty());
    assert(lote.getErro().find("entrada") != std::string::npos);

    const auto entrada = temporario.arquivo("comandos.txt");
    gravarArquivo(entrada, "HOJE;2027-01-01\n");
    const auto pastaInexistente = temporario.arquivo("pasta-inexistente");
    const auto saidaInvalida = pastaInexistente / "resultado.txt";
    assert(!lote.processar(entrada.string(), saidaInvalida.string()));
    assert(!lote.getErro().empty());
    assert(lote.getErro().find("gravar") != std::string::npos);
}

} // namespace

int main() {
    testaReservasEAvaliaDisponibilidade();
    testaCadastroDeClientesPelaFachada();
    testaCadastroDeQuadrasPelaFachada();
    testaCategoriasEAdicionaisDePreco();
    testaPoliticasDeReembolso();
    testaReservasPertencemAoServico();
    testaEstadosDeReservaEHorario();
    testaFaltasBloqueiamCliente();
    testaAvaliacoesEReclamacoes();
    testaManutencaoCancelaReservasEBloqueiaPeriodo();
    testaCliEmLoteExecutaFluxoDeReservaEAvaliacao();
    testaCliEmLoteContinuaAposComandosInvalidos();
    testaCliEmLoteInformaFalhasDeArquivos();
}