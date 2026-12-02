// Testes das regras do sistema, sem a interface grafica.
//   make test
// Cada CHECK mostra o que falhou; no fim, o programa devolve 0 se tudo passou.

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

#include "estrategias/estrategiaMensalista.hpp"
#include "estrategias/estrategiaPadrao.hpp"
#include "estrategias/estrategiaPico.hpp"
#include "sistema/sistemagestao.hpp"

// ------------------------------------------------------------ mini framework ----
static int totalChecagens = 0;
static int totalFalhas = 0;

static void verificar(bool ok, const char* texto, int linha) {
    totalChecagens++;
    if (!ok) {
        totalFalhas++;
        std::cout << "  FALHOU (linha " << linha << "): " << texto << "\n";
    }
}
#define CHECK(condicao) verificar((condicao), #condicao, __LINE__)

static bool perto(double a, double b) {
    return std::fabs(a - b) < 0.005;
}

static bool contem(const std::string& texto, const std::string& trecho) {
    return texto.find(trecho) != std::string::npos;
}

// ----------------------------------------------------------------- apoio ----
static const TipoQuadra FUTEBOL_APENAS[] = {TipoQuadra::Futebol};

static int novoCliente(SistemaGestao& s, const std::string& nome = "Ana") {
    return s.cadastrarCliente(nome, nome + "@email.com");
}

static int novaQuadra(SistemaGestao& s, Categoria categoria = Categoria::Simples,
                      TipoPolitica politica = TipoPolitica::Flexivel, double preco = 100.0) {
    return s.cadastrarQuadra("Quadra", "Bloco A", preco, categoria, FUTEBOL_APENAS, 1, politica);
}

// Cria o sistema com "hoje" = 2026-11-01 (as reservas de teste ficam depois dessa data).
static void prepararHoje(SistemaGestao& s) {
    s.definirDataHoje("2026-11-01");
}

// ------------------------------------------------------------------ testes ----
static void testePrecosPorCategoria() {
    std::cout << "Precos por categoria\n";
    SistemaGestao s;
    prepararHoje(s);
    int simples = novaQuadra(s, Categoria::Simples);
    int coberta = novaQuadra(s, Categoria::Coberta);
    int iluminada = novaQuadra(s, Categoria::Iluminada);
    int premium = novaQuadra(s, Categoria::Premium);

    // Durante o dia (10h-12h): so a coberta tem acrescimo.
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(2, 10), 200.0));
    CHECK(perto(s.buscarQuadra(coberta)->calcularValorReserva(2, 10), 230.0));
    CHECK(perto(s.buscarQuadra(iluminada)->calcularValorReserva(2, 10), 200.0));
    CHECK(perto(s.buscarQuadra(premium)->calcularValorReserva(2, 10), 230.0));

    // 17h-20h: as horas das 18h e 19h pagam +R$ 10 cada (iluminada e premium).
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(3, 17), 300.0));
    CHECK(perto(s.buscarQuadra(iluminada)->calcularValorReserva(3, 17), 320.0));
    CHECK(perto(s.buscarQuadra(premium)->calcularValorReserva(3, 17), 365.0));

    CHECK(s.buscarQuadra(simples)->getCategoria() == "Simples");
    CHECK(contem(s.buscarQuadra(premium)->getCategoria(), "Premium"));

    // O valor da reserva criada usa a mesma conta.
    int cliente = novoCliente(s);
    int reserva = s.criarReserva(cliente, premium, "2026-11-05", 17, 3);
    CHECK(reserva != -1);
    CHECK(perto(s.buscarReserva(reserva)->getValorTotal(), 365.0));
}

static void testeConflitoEDatas() {
    std::cout << "Conflito de horario e validacao de data\n";
    SistemaGestao s;
    prepararHoje(s);
    int cliente = novoCliente(s);
    int quadra = novaQuadra(s);
    int outraQuadra = novaQuadra(s);

    CHECK(s.criarReserva(cliente, quadra, "2026-11-10", 10, 2) != -1);  // 10h-12h

    CHECK(s.criarReserva(cliente, quadra, "2026-11-10", 11, 1) == -1);  // sobrepoe
    CHECK(contem(s.getUltimoErro(), "reserva nesse horário"));
    CHECK(s.criarReserva(cliente, quadra, "2026-11-10", 9, 2) == -1);   // sobrepoe o comeco
    CHECK(s.criarReserva(cliente, quadra, "2026-11-10", 10, 2) == -1);  // identica

    CHECK(s.criarReserva(cliente, quadra, "2026-11-10", 12, 1) != -1);   // comeca quando a outra acaba
    CHECK(s.criarReserva(cliente, quadra, "2026-11-10", 9, 1) != -1);    // termina quando a outra comeca
    CHECK(s.criarReserva(cliente, outraQuadra, "2026-11-10", 10, 2) != -1);  // outra quadra
    CHECK(s.criarReserva(cliente, quadra, "2026-11-11", 10, 2) != -1);   // outro dia

    CHECK(s.criarReserva(cliente, quadra, "2026-10-31", 10, 1) == -1);  // data passada
    CHECK(contem(s.getUltimoErro(), "já passou"));
    CHECK(s.criarReserva(cliente, quadra, "2026-11-01", 10, 1) != -1);  // hoje pode

    CHECK(s.criarReserva(cliente, quadra, "2026-13-01", 10, 1) == -1);  // data inexistente
    CHECK(s.criarReserva(cliente, quadra, "2026-02-30", 10, 1) == -1);
    CHECK(s.criarReserva(cliente, quadra, "01/12/2026", 10, 1) == -1);  // formato errado
    CHECK(s.criarReserva(cliente, quadra, "2026-12-01", 24, 1) == -1);  // hora invalida
    CHECK(s.criarReserva(cliente, quadra, "2026-12-01", 10, 0) == -1);  // duracao invalida
    CHECK(s.criarReserva(cliente, quadra, "2026-12-01", 23, 2) == -1);  // passa da meia-noite
}

static void testeReembolsoDasPoliticas() {
    std::cout << "Reembolso nas tres politicas de cancelamento\n";
    SistemaGestao s;
    prepararHoje(s);  // hoje = 2026-11-01
    int cliente = novoCliente(s);

    // Cada politica numa quadra; a reserva custa R$ 100 (1 hora, quadra simples).
    int flexivel = novaQuadra(s, Categoria::Simples, TipoPolitica::Flexivel);
    int moderada = novaQuadra(s, Categoria::Simples, TipoPolitica::Moderada);
    int rigida = novaQuadra(s, Categoria::Simples, TipoPolitica::Rigida);

    struct Caso {
        int quadra;
        const char* data;
        double esperado;
    };
    const Caso casos[] = {
        {flexivel, "2026-11-06", 100.0},  // 5 dias
        {flexivel, "2026-11-02", 100.0},  // 1 dia
        {flexivel, "2026-11-01", 50.0},   // no proprio dia
        {moderada, "2026-11-04", 100.0},  // 3 dias
        {moderada, "2026-11-03", 50.0},   // 2 dias
        {moderada, "2026-11-02", 50.0},   // 1 dia
        {moderada, "2026-11-01", 0.0},    // no proprio dia
        {rigida, "2026-11-08", 50.0},     // 7 dias
        {rigida, "2026-11-07", 0.0},      // 6 dias
        {rigida, "2026-11-01", 0.0},      // no proprio dia
    };
    for (const Caso& caso : casos) {
        int reserva = s.criarReserva(cliente, caso.quadra, caso.data, 10, 1);
        double reembolso = s.cancelarReserva(reserva);
        CHECK(perto(reembolso, caso.esperado));
        CHECK(s.buscarReserva(reserva)->getStatus() == StatusReserva::Cancelada);
        CHECK(perto(s.buscarReserva(reserva)->getReembolso(), caso.esperado));
    }

    // Reserva cancelada libera o horario e nao pode ser cancelada de novo.
    int r = s.criarReserva(cliente, flexivel, "2026-11-20", 8, 1);
    s.cancelarReserva(r);
    CHECK(s.cancelarReserva(r) == -1);
    CHECK(s.criarReserva(cliente, flexivel, "2026-11-20", 8, 1) != -1);

    // Textos das politicas
    CHECK(s.buscarQuadra(rigida)->getPolitica()->getNome() == "Rígida");
    CHECK(contem(s.buscarQuadra(moderada)->getPolitica()->getDescricao(), "3 dias"));
}

static void testeFaltasEBloqueio() {
    std::cout << "Tres faltas bloqueiam o cliente\n";
    SistemaGestao s;
    prepararHoje(s);
    s.definirHoraAgora(23);  // todas as reservas de hoje ja comecaram
    int cliente = novoCliente(s);
    int quadra = novaQuadra(s);

    for (int hora = 8; hora <= 10; hora++) {
        CHECK(!s.buscarCliente(cliente)->estaBloqueado());
        int reserva = s.criarReserva(cliente, quadra, "2026-11-01", hora, 1);
        CHECK(s.registrarFalta(reserva));
        CHECK(s.buscarReserva(reserva)->getStatus() == StatusReserva::Falta);
    }
    CHECK(s.buscarCliente(cliente)->getFaltas() == 3);
    CHECK(s.buscarCliente(cliente)->estaBloqueado());
    CHECK(contem(s.getUltimoAviso(), "bloqueado"));

    CHECK(s.criarReserva(cliente, quadra, "2026-11-20", 10, 1) == -1);
    CHECK(contem(s.getUltimoErro(), "bloqueado"));

    CHECK(s.desbloquearCliente(cliente));
    CHECK(!s.buscarCliente(cliente)->estaBloqueado());
    CHECK(s.criarReserva(cliente, quadra, "2026-11-20", 10, 1) != -1);
}

static void testeReclamacoesECupom() {
    std::cout << "Tres reclamacoes inativam a quadra, cupom de 15%\n";
    SistemaGestao s;
    prepararHoje(s);
    s.definirHoraAgora(23);
    int cliente = novoCliente(s);
    int quadra = novaQuadra(s);
    int outra = novaQuadra(s);

    int reservas[3];
    for (int i = 0; i < 3; i++) {
        reservas[i] = s.criarReserva(cliente, quadra, "2026-11-01", 8 + i, 1);
        CHECK(s.concluirReserva(reservas[i]));
    }

    CHECK(s.avaliarReserva(reservas[0], 1, "ruim") != -1);
    CHECK(s.buscarQuadra(quadra)->getReclamacoes() == 1);
    CHECK(s.buscarCliente(cliente)->getDescontoProximaReserva() == 15);
    CHECK(s.buscarQuadra(quadra)->isAtiva());

    CHECK(s.avaliarReserva(reservas[1], 2, "fraca") != -1);
    CHECK(s.buscarQuadra(quadra)->isAtiva());

    CHECK(s.avaliarReserva(reservas[2], 1, "pessima") != -1);
    CHECK(s.buscarQuadra(quadra)->getReclamacoes() == 3);
    CHECK(!s.buscarQuadra(quadra)->isAtiva());
    CHECK(contem(s.getUltimoAviso(), "revisão"));

    // Quadra inativa nao aceita reserva.
    CHECK(s.criarReserva(cliente, quadra, "2026-11-20", 10, 1) == -1);
    CHECK(contem(s.getUltimoErro(), "inativa"));

    // O cupom de 15% vale so para a proxima reserva.
    int comCupom = s.criarReserva(cliente, outra, "2026-11-20", 10, 1);
    CHECK(perto(s.buscarReserva(comCupom)->getValorTotal(), 85.0));
    CHECK(s.buscarReserva(comCupom)->getDesconto() == 15);
    CHECK(contem(s.getUltimoAviso(), "15%"));
    CHECK(s.buscarCliente(cliente)->getDescontoProximaReserva() == 0);
    int semCupom = s.criarReserva(cliente, outra, "2026-11-21", 10, 1);
    CHECK(perto(s.buscarReserva(semCupom)->getValorTotal(), 100.0));

    // Reativar manualmente.
    CHECK(s.alternarAtivaQuadra(quadra));
    CHECK(s.buscarQuadra(quadra)->isAtiva());
}

static void testeAvaliacoes() {
    std::cout << "Avaliacoes, media e destaque\n";
    SistemaGestao s;
    prepararHoje(s);
    s.definirHoraAgora(23);
    int cliente = novoCliente(s);
    int quadra = novaQuadra(s);

    int confirmada = s.criarReserva(cliente, quadra, "2026-11-01", 8, 1);
    CHECK(s.avaliarReserva(confirmada, 5, "") == -1);  // so reservas concluidas
    CHECK(s.concluirReserva(confirmada));
    CHECK(s.avaliarReserva(confirmada, 0, "") == -1);  // nota fora de 1 a 5
    CHECK(s.avaliarReserva(confirmada, 6, "") == -1);
    int primeira = s.avaliarReserva(confirmada, 5, "otima");
    CHECK(primeira != -1);
    CHECK(s.avaliarReserva(confirmada, 5, "de novo") == -1);  // uma por reserva
    CHECK(contem(s.getUltimoErro(), "já foi avaliada"));

    // Nota alta nao gera reclamacao nem cupom.
    CHECK(s.buscarQuadra(quadra)->getReclamacoes() == 0);
    CHECK(s.buscarCliente(cliente)->getDescontoProximaReserva() == 0);

    CHECK(!s.quadraEmDestaque(quadra));  // so 1 avaliacao
    int segunda = s.criarReserva(cliente, quadra, "2026-11-01", 9, 1);
    s.concluirReserva(segunda);
    s.avaliarReserva(segunda, 5, "");
    CHECK(!s.quadraEmDestaque(quadra));  // 2 avaliacoes
    int terceira = s.criarReserva(cliente, quadra, "2026-11-01", 10, 1);
    s.concluirReserva(terceira);
    s.avaliarReserva(terceira, 4, "");
    CHECK(s.contarAvaliacoesDaQuadra(quadra) == 3);
    CHECK(perto(s.mediaDaQuadra(quadra), 14.0 / 3.0));
    CHECK(s.quadraEmDestaque(quadra));  // media 4,67 com 3 avaliacoes

    CHECK(perto(s.mediaDaQuadra(novaQuadra(s)), 0.0));  // sem avaliacoes

    // A avaliacao liga reserva, cliente e quadra.
    const Avaliacao* a = s.getAvaliacao(0);
    CHECK(a != nullptr);
    CHECK(a->getId() == primeira);
    CHECK(a->getReservaId() == confirmada);
    CHECK(a->getClienteId() == cliente);
    CHECK(a->getQuadraId() == quadra);
    CHECK(!a->ehReclamacao());
}

static void testeManutencao() {
    std::cout << "Manutencao cancela reservas e da cupom de 10%\n";
    SistemaGestao s;
    prepararHoje(s);
    int cliente = novoCliente(s);
    int quadra = novaQuadra(s, Categoria::Coberta);

    int dentro = s.criarReserva(cliente, quadra, "2026-11-12", 10, 2);   // R$ 230
    int fora = s.criarReserva(cliente, quadra, "2026-11-20", 10, 1);
    int outroCliente = novoCliente(s, "Bia");
    int dentro2 = s.criarReserva(outroCliente, quadra, "2026-11-10", 8, 1);  // R$ 115

    CHECK(s.registrarManutencao(quadra, "2026-11-12", "2026-11-05", "x") == -1);  // fim < inicio
    CHECK(s.registrarManutencao(quadra, "2026-11-05", "2026-11-15", "") == -1);   // sem motivo
    int manutencao = s.registrarManutencao(quadra, "2026-11-10", "2026-11-15", "piso quebrado");
    CHECK(manutencao != -1);
    CHECK(contem(s.getUltimoAviso(), "2 reserva(s) cancelada(s)"));

    CHECK(s.buscarReserva(dentro)->getStatus() == StatusReserva::Cancelada);
    CHECK(perto(s.buscarReserva(dentro)->getReembolso(), 230.0));  // reembolso total
    CHECK(perto(s.buscarReserva(dentro2)->getReembolso(), 115.0));
    CHECK(s.buscarReserva(fora)->estaAtiva());
    CHECK(s.buscarCliente(cliente)->getDescontoProximaReserva() == 10);
    CHECK(s.buscarCliente(outroCliente)->getDescontoProximaReserva() == 10);

    // Enquanto aberta, a quadra nao aceita reservas nas datas cobertas.
    CHECK(s.criarReserva(cliente, quadra, "2026-11-13", 10, 1) == -1);
    CHECK(contem(s.getUltimoErro(), "manutenção"));
    CHECK(s.criarReserva(cliente, quadra, "2026-11-16", 10, 1) != -1);  // depois do periodo

    CHECK(s.encerrarManutencao(manutencao));
    CHECK(!s.encerrarManutencao(manutencao));  // ja encerrada
    CHECK(s.criarReserva(cliente, quadra, "2026-11-13", 10, 1) != -1);

    // O cupom de 10% e usado na proxima reserva (R$ 115 -> R$ 103,50).
    CHECK(perto(s.buscarReserva(s.criarReserva(outroCliente, quadra, "2026-11-25", 9, 1))->getValorTotal(),
                103.5));

    // Sem reservas afetadas
    int outraQuadra = novaQuadra(s);
    CHECK(s.registrarManutencao(outraQuadra, "2026-12-01", "2026-12-02", "rede") != -1);
    CHECK(contem(s.getUltimoAviso(), "Nenhuma reserva"));
}

static void testeEstrategiasDePreco() {
    std::cout << "Estrategias de preco (Strategy)\n";
    SistemaGestao s;
    prepararHoje(s);
    int cliente = novoCliente(s);
    int simples = novaQuadra(s, Categoria::Simples);
    int premium = novaQuadra(s, Categoria::Premium);

    // Todas comecam na estrategia Padrao.
    CHECK(s.buscarQuadra(simples)->getEstrategia()->getNome() == "Padrão");

    // Mensalista: 15% de desconto.
    CHECK(s.definirEstrategiaQuadra(simples, TipoEstrategia::Mensalista));
    CHECK(s.buscarQuadra(simples)->getEstrategia()->getNome() == "Mensalista");
    CHECK(contem(s.getUltimoAviso(), "próximas reservas"));
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(2, 10), 170.0));

    // Pico: +20% nas horas 18, 19, 20 e 21 (17h normal; 22h normal).
    CHECK(s.definirEstrategiaQuadra(simples, TipoEstrategia::Pico));
    CHECK(s.buscarQuadra(simples)->getEstrategia()->getNome() == "Horário de pico");
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(3, 17), 340.0));  // 100+120+120
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(2, 21), 220.0));  // 120+100
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(2, 10), 200.0));  // fora do pico

    // A estrategia vale para a reserva criada...
    int pico = s.criarReserva(cliente, simples, "2026-11-10", 18, 1);
    CHECK(perto(s.buscarReserva(pico)->getValorTotal(), 120.0));
    // ...mas trocar depois nao mexe em reservas que ja existem.
    s.definirEstrategiaQuadra(simples, TipoEstrategia::Padrao);
    CHECK(perto(s.buscarReserva(pico)->getValorTotal(), 120.0));
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(1, 18), 100.0));

    // A estrategia soma com os adicionais da categoria: Premium + Pico, 17h-20h.
    // base: 100 + 120 + 120 = 340; coberta +15% = 391; iluminada +R$ 10 x 2 = 411.
    s.definirEstrategiaQuadra(premium, TipoEstrategia::Pico);
    CHECK(perto(s.buscarQuadra(premium)->calcularValorReserva(3, 17), 411.0));

    CHECK(!s.definirEstrategiaQuadra(999, TipoEstrategia::Pico));
    CHECK(contem(s.getUltimoErro(), "quadra"));

    // As classes de estrategia sozinhas.
    EstrategiaPadrao padrao;
    EstrategiaMensalista mensalista;
    EstrategiaPico pico2;
    CHECK(perto(padrao.calcularPreco(80, 3, 10), 240.0));
    CHECK(perto(mensalista.calcularPreco(80, 3, 10), 204.0));
    CHECK(perto(pico2.calcularPreco(80, 1, 18), 96.0));
    CHECK(mensalista.getDescricao() == "15% de desconto");

    // Estrategia passada ao construtor.
    QuadraCoberta coberta("C", "L", FUTEBOL_APENAS, 1, 100.0, TipoPolitica::Flexivel,
                          new EstrategiaMensalista());
    CHECK(perto(coberta.calcularValorReserva(1, 10), 97.75));  // 100 x 0,85 x 1,15
}

static void testeTrocaDeEstrategiaRepetida() {
    std::cout << "setEstrategiaPreco com o mesmo objeto (antes: apagava e depois usava)\n";
    Quadra quadra("Q", "L", FUTEBOL_APENAS, 1, 100.0);
    EstrategiaPreco* atual = const_cast<EstrategiaPreco*>(quadra.getEstrategia());

    quadra.setEstrategiaPreco(atual);  // o mesmo objeto
    CHECK(quadra.getEstrategia() == atual);
    CHECK(perto(quadra.calcularValorReserva(1, 10), 100.0));  // o AddressSanitizer pegaria um uso apos apagar

    quadra.setEstrategiaPreco(nullptr);  // nullptr nao muda nada
    CHECK(quadra.getEstrategia() == atual);

    EstrategiaPreco* nova = new EstrategiaMensalista();
    quadra.setEstrategiaPreco(nova);
    CHECK(quadra.getEstrategia() == nova);
    CHECK(perto(quadra.calcularValorReserva(1, 10), 85.0));
}

static void testeHoraDeConcluirEFalta() {
    std::cout << "Nao da para concluir nem registrar falta antes da hora\n";
    SistemaGestao s;
    prepararHoje(s);  // hoje = 2026-11-01, hora = 0
    int cliente = novoCliente(s);
    int quadra = novaQuadra(s);

    CHECK(s.getHoraAgora() == 0);
    CHECK(!s.definirHoraAgora(24));
    CHECK(!s.definirHoraAgora(-1));
    CHECK(s.getHoraAgora() == 0);

    int reserva = s.criarReserva(cliente, quadra, "2026-11-01", 18, 2);  // hoje, 18h-20h
    s.definirHoraAgora(10);
    CHECK(!s.concluirReserva(reserva));
    CHECK(contem(s.getUltimoErro(), "18h"));
    CHECK(contem(s.getUltimoErro(), "10h"));
    CHECK(!s.registrarFalta(reserva));
    CHECK(s.buscarReserva(reserva)->estaAtiva());
    CHECK(s.buscarCliente(cliente)->getFaltas() == 0);

    s.definirHoraAgora(17);
    CHECK(!s.concluirReserva(reserva));  // 17h ainda e antes
    s.definirHoraAgora(18);
    CHECK(s.concluirReserva(reserva));  // a partir da hora de inicio pode
    CHECK(s.buscarReserva(reserva)->getStatus() == StatusReserva::Concluida);

    // Reserva de um dia futuro: nunca pode, qualquer que seja a hora.
    int futura = s.criarReserva(cliente, quadra, "2026-11-02", 8, 1);
    s.definirHoraAgora(23);
    CHECK(!s.concluirReserva(futura));
    CHECK(contem(s.getUltimoErro(), "ainda não aconteceu"));
    CHECK(!s.registrarFalta(futura));

    // Quando o dia chega, pode (se a hora ja passou).
    s.definirDataHoje("2026-11-02");
    s.definirHoraAgora(7);
    CHECK(!s.concluirReserva(futura));  // hoje, mas so comeca as 8h
    s.definirHoraAgora(8);
    CHECK(s.registrarFalta(futura));

    // Dia ja passado: pode em qualquer hora.
    int antiga = s.criarReserva(cliente, quadra, "2026-11-02", 22, 1);
    s.definirDataHoje("2026-11-03");
    s.definirHoraAgora(0);
    CHECK(s.concluirReserva(antiga));
}

static void testeIndicesInvalidos() {
    std::cout << "Acesso por posicao invalida\n";
    SistemaGestao s;
    prepararHoje(s);
    CHECK(s.getCliente(0) == nullptr);  // vazio
    CHECK(s.getQuadra(0) == nullptr);
    int cliente = novoCliente(s);
    const TipoQuadra tipos[] = {TipoQuadra::Futebol, TipoQuadra::Padel};
    int quadra = s.cadastrarQuadra("Q", "L", 50.0, Categoria::Simples, tipos, 2);
    int reserva = s.criarReserva(cliente, quadra, "2026-11-10", 10, 1);
    s.definirHoraAgora(23);
    int outra = s.criarReserva(cliente, quadra, "2026-11-01", 10, 1);
    s.concluirReserva(outra);
    s.avaliarReserva(outra, 5, "");
    s.registrarManutencao(quadra, "2026-12-01", "2026-12-02", "x");

    CHECK(s.getCliente(0) != nullptr);
    CHECK(s.getCliente(-1) == nullptr);
    CHECK(s.getCliente(1) == nullptr);
    CHECK(s.getCliente(1000) == nullptr);
    CHECK(s.getQuadra(-1) == nullptr);
    CHECK(s.getQuadra(1) == nullptr);
    CHECK(s.getReserva(0) != nullptr);
    CHECK(s.getReserva(-1) == nullptr);
    CHECK(s.getReserva(2) == nullptr);
    CHECK(s.getAvaliacao(0) != nullptr);
    CHECK(s.getAvaliacao(-1) == nullptr);
    CHECK(s.getAvaliacao(1) == nullptr);
    CHECK(s.getManutencao(0) != nullptr);
    CHECK(s.getManutencao(-1) == nullptr);
    CHECK(s.getManutencao(1) == nullptr);

    CHECK(s.getReservaAtiva(0) != nullptr);  // so a reserva de 2026-11-10 continua ativa
    CHECK(s.getReservaAtiva(0)->getId() == reserva);
    CHECK(s.getReservaAtiva(-1) == nullptr);
    CHECK(s.getReservaAtiva(1) == nullptr);
    CHECK(Reserva::getReservaAtiva(500) == nullptr);

    // Cliente: lista de reservas
    const Cliente* c = s.getCliente(0);
    CHECK(c->getQtdReservas() == 2);
    CHECK(c->getReserva(0) != nullptr);
    CHECK(c->getReserva(1) != nullptr);
    CHECK(c->getReserva(-1) == nullptr);
    CHECK(c->getReserva(2) == nullptr);

    // Quadra: modalidades
    const Quadra* q = s.getQuadra(0);
    CHECK(q->getQtdTipos() == 2);
    CHECK(q->getTipo(0) == TipoQuadra::Futebol);
    CHECK(q->getTipo(1) == TipoQuadra::Padel);
    CHECK(q->tiposComoTexto() == "Futebol, Padel");
    bool lancou = false;
    try {
        q->getTipo(2);
    } catch (const std::out_of_range&) {
        lancou = true;
    }
    CHECK(lancou);
    lancou = false;
    try {
        q->getTipo(-1);
    } catch (const std::out_of_range&) {
        lancou = true;
    }
    CHECK(lancou);
}

static void testeIdsPorClasse() {
    std::cout << "Cada classe tem a sua propria contagem de ids\n";
    SistemaGestao s;
    int c1 = novoCliente(s);
    int q1 = novaQuadra(s);
    int c2 = novoCliente(s);  // se o contador fosse compartilhado, pularia numeros
    int q2 = novaQuadra(s);
    CHECK(c2 == c1 + 1);
    CHECK(q2 == q1 + 1);
    CHECK(s.buscarCliente(c1) != s.buscarCliente(c2));
}

static void testeSobrecargasEMetodosExtras() {
    std::cout << "Sobrecargas e metodos que a interface nao usa\n";
    SistemaGestao s;
    prepararHoje(s);
    int cliente = novoCliente(s);
    int quadra = novaQuadra(s, Categoria::Coberta);

    // criarReserva sem duracao = 1 hora
    int curta = s.criarReserva(cliente, quadra, "2026-11-10", 8);
    CHECK(curta != -1);
    CHECK(s.buscarReserva(curta)->getDuracaoHoras() == 1);
    CHECK(s.buscarReserva(curta)->getHorarioFim() == 9);
    CHECK(perto(s.buscarReserva(curta)->getValorTotal(), 115.0));

    // criarReserva e cancelarReserva recebendo objetos (o sistema so devolve ponteiros
    // const, entao o teste precisa de const_cast para chamar).
    Cliente& clienteRef = const_cast<Cliente&>(*s.buscarCliente(cliente));
    Quadra& quadraRef = const_cast<Quadra&>(*s.buscarQuadra(quadra));
    Reserva* porObjeto = s.criarReserva(clienteRef, quadraRef, "2026-11-10", 9, 2);
    CHECK(porObjeto != nullptr);
    CHECK(porObjeto->getDuracaoHoras() == 2);
    CHECK(s.criarReserva(clienteRef, quadraRef, "2026-11-10", 9, 1) == nullptr);  // conflito
    CHECK(s.cancelarReserva(*porObjeto));
    CHECK(porObjeto->getStatus() == StatusReserva::Cancelada);
    CHECK(!s.cancelarReserva(*porObjeto));  // ja cancelada

    // Objeto que nao e do sistema e recusado.
    Quadra estranha("Fora", "L", FUTEBOL_APENAS, 1, 10.0);
    CHECK(s.criarReserva(clienteRef, estranha, "2026-11-12", 8, 1) == nullptr);
    CHECK(contem(s.getUltimoErro(), "não cadastrados"));

    // Reservas ativas
    CHECK(s.contarReservasAtivas() == 1);
    CHECK(s.getReservaAtiva(0)->getId() == curta);

    // Conflito entre duas reservas (so compara data e horario)
    int tarde = s.criarReserva(cliente, quadra, "2026-11-10", 15, 2);  // 15h-17h
    int mesmaHora = s.criarReserva(cliente, novaQuadra(s), "2026-11-10", 16, 2);  // 16h-18h
    int outroDia = s.criarReserva(cliente, quadra, "2026-11-11", 15, 2);
    CHECK(s.buscarReserva(tarde)->temConflitoComOutraReserva(*s.buscarReserva(mesmaHora)));
    CHECK(s.buscarReserva(mesmaHora)->temConflitoComOutraReserva(*s.buscarReserva(tarde)));
    CHECK(!s.buscarReserva(tarde)->temConflitoComOutraReserva(*s.buscarReserva(outroDia)));
    CHECK(!s.buscarReserva(tarde)->temConflitoComOutraReserva(*s.buscarReserva(curta)));

    // Calculo sem horario (estimativa de dia, sem estrategia)
    CHECK(perto(s.buscarQuadra(quadra)->calcularValorReserva(3), 345.0));  // coberta: 300 x 1,15
    int simples = novaQuadra(s, Categoria::Simples);
    int iluminada = novaQuadra(s, Categoria::Iluminada);
    int premium = novaQuadra(s, Categoria::Premium);
    CHECK(perto(s.buscarQuadra(simples)->calcularValorReserva(3), 300.0));
    CHECK(perto(s.buscarQuadra(iluminada)->calcularValorReserva(3), 300.0));
    CHECK(perto(s.buscarQuadra(premium)->calcularValorReserva(3), 345.0));

    // verificarDisponibilidade
    CHECK(!s.verificarDisponibilidade(*s.buscarQuadra(quadra), "2026-11-10", 8, 1));
    CHECK(s.verificarDisponibilidade(*s.buscarQuadra(quadra), "2026-11-10", 12, 1));
    CHECK(!s.verificarDisponibilidade(*s.buscarQuadra(quadra), "data ruim", 8, 1));
}

static void testeCadastros() {
    std::cout << "Validacao dos cadastros\n";
    SistemaGestao s;
    CHECK(s.cadastrarCliente("", "a@b.com") == -1);
    CHECK(s.cadastrarCliente("Ana", "") == -1);
    CHECK(s.cadastrarCliente("Ana", "sem-arroba") == -1);
    CHECK(s.cadastrarCliente("Ana", "ana@b.com") != -1);

    CHECK(s.cadastrarQuadra("", "L", 10, Categoria::Simples, FUTEBOL_APENAS, 1) == -1);
    CHECK(s.cadastrarQuadra("Q", "", 10, Categoria::Simples, FUTEBOL_APENAS, 1) == -1);
    CHECK(s.cadastrarQuadra("Q", "L", 0, Categoria::Simples, FUTEBOL_APENAS, 1) == -1);
    CHECK(s.cadastrarQuadra("Q", "L", 10, Categoria::Simples, FUTEBOL_APENAS, 0) == -1);
    CHECK(s.cadastrarQuadra("Q", "L", 10, Categoria::Simples, FUTEBOL_APENAS, 1) != -1);

    CHECK(!s.definirDataHoje("amanha"));
    CHECK(s.definirDataHoje("2028-02-29"));  // ano bissexto
    CHECK(!s.definirDataHoje("2027-02-29"));
    CHECK(SistemaGestao::diferencaEmDias("2026-12-31", "2027-01-02") == 2);
    CHECK(SistemaGestao::diferencaEmDias("2026-11-05", "2026-11-01") == -4);
    CHECK(SistemaGestao::diferencaEmDias("2028-02-28", "2028-03-01") == 2);  // bissexto
}

static void testeSemLimiteDeCadastros() {
    std::cout << "Clientes, quadras e avaliacoes crescem sem limite fixo\n";
    SistemaGestao s;
    prepararHoje(s);
    int ultimoCliente = -1;
    for (int i = 0; i < 150; i++) {  // antes o limite era 100
        ultimoCliente = novoCliente(s, "Cliente" + std::to_string(i));
        CHECK(ultimoCliente != -1);
    }
    int ultimaQuadra = -1;
    for (int i = 0; i < 60; i++) {  // antes o limite era 50
        ultimaQuadra = novaQuadra(s);
        CHECK(ultimaQuadra != -1);
    }
    CHECK(s.getQtdClientes() == 150);
    CHECK(s.getQtdQuadras() == 60);
    // Os dados antigos continuam certos depois que a lista cresceu.
    CHECK(s.getCliente(0)->getNome() == "Cliente0");
    CHECK(s.buscarCliente(ultimoCliente)->getNome() == "Cliente149");
    CHECK(s.buscarQuadra(ultimaQuadra) == s.getQuadra(59));
    CHECK(s.getCliente(150) == nullptr);
}

// -------------------------------------------------------------------- main ----
int main() {
    testePrecosPorCategoria();
    testeConflitoEDatas();
    testeReembolsoDasPoliticas();
    testeFaltasEBloqueio();
    testeReclamacoesECupom();
    testeAvaliacoes();
    testeManutencao();
    testeEstrategiasDePreco();
    testeTrocaDeEstrategiaRepetida();
    testeHoraDeConcluirEFalta();
    testeIndicesInvalidos();
    testeIdsPorClasse();
    testeSobrecargasEMetodosExtras();
    testeCadastros();
    testeSemLimiteDeCadastros();

    std::cout << "\n" << (totalChecagens - totalFalhas) << " de " << totalChecagens
              << " verificacoes passaram.\n";
    return totalFalhas == 0 ? 0 : 1;
}
