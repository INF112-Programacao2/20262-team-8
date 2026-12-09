#include "sistema/sistemagestao.hpp"
#include "util/data.hpp"

// Monta os servicos e liga um no outro. O ServicoReservas conhece a manutencao so pela
// interface ConsultaManutencao (por isso ela e ligada depois que os dois existem).
SistemaGestao::SistemaGestao()
    : clientes_(mensagens_),
      quadras_(mensagens_),
      reservas_(mensagens_, relogio_, clientes_, quadras_),
      manutencoes_(mensagens_, relogio_, quadras_, reservas_),
      avaliacoes_(mensagens_, reservas_, clientes_, quadras_) {
    reservas_.definirConsultaManutencao(&manutencoes_);
}

// Cadastro compartilhado: a interface e o modo headless trabalham com os mesmos espacos.
void SistemaGestao::cadastrarEspacosUFV() {
    if (getQtdQuadras() > 0) return;
    const std::string local = "Avenida P. H. Rolfs, s/nº, Campus Universitário, Viçosa-MG";
    const TipoQuadra atletismo[] = {TipoQuadra::Atletismo};
    const TipoQuadra dojo[] = {TipoQuadra::Basquete, TipoQuadra::Futsal, TipoQuadra::Volei, TipoQuadra::Handebol};
    const TipoQuadra natacao[] = {TipoQuadra::Natacao};
    const TipoQuadra futsal[] = {TipoQuadra::Futsal};
    const TipoQuadra volei[] = {TipoQuadra::Volei};
    // Categoria representa os recursos fisicos do espaco:
    // Simples = descoberta e sem iluminacao; Iluminada = descoberta e iluminada;
    // Premium = coberta e iluminada, com adicional unico de 20%.
    // Cada espaco recebe tambem uma politica de cancelamento definida.
    cadastrarQuadra("Pista de Atletismo da UFV", local, 20.0, Categoria::Iluminada,
                    atletismo, 1, TipoPolitica::Moderada);
    cadastrarQuadra("Dojo da UFV", local, 50.0, Categoria::Premium,
                    dojo, 4, TipoPolitica::Flexivel);
    cadastrarQuadra("Piscina Olímpica da UFV", local, 70.0, Categoria::Simples,
                    natacao, 1, TipoPolitica::Rigida);
    cadastrarQuadra("Quadra de Futsal da UFV", local, 50.0, Categoria::Premium,
                    futsal, 1, TipoPolitica::Moderada);
    cadastrarQuadra("Quadra de Vôlei do DCE", local, 40.0, Categoria::Premium,
                    volei, 1, TipoPolitica::Flexivel);
}

// ===================================================== data de hoje ====
bool SistemaGestao::definirDataHoje(const std::string& data) {
    return executarOperacao<bool>([&]() {
        if (!Data::valida(data)) {
            throw ErroValidacao("Data de hoje inválida. Use o formato DD/MM/AAAA.");
        }
        if (data < relogio_.getData()) {
            throw ErroValidacao("Não é possível alterar a data para antes da data atual.");
        }
        if (!relogio_.definirData(data)) {
            throw ErroValidacao("Não foi possível atualizar a data do sistema.");
        }
        return true;
    }, false);
}

std::string SistemaGestao::getDataHoje() const {
    return relogio_.getData();
}
// ===================================================== hora de agora ====
bool SistemaGestao::definirHoraAgora(int hora) {
    return executarOperacao<bool>([&]() {
        if (!relogio_.definirHora(hora)) {
            throw ErroValidacao("Hora inválida (0 a 23).");
        }
        return true;
    }, false);
}

int SistemaGestao::getHoraAgora() const {
    return relogio_.getHora();
}

// ============================================================ cadastros ====
int SistemaGestao::cadastrarCliente(const std::string& nome, const std::string& email) {
    return executarOperacao<int>([&]() { return clientes_.cadastrar(nome, email); }, -1);
}

int SistemaGestao::cadastrarClienteContato(const std::string& nome, const std::string& contato) {
    return executarOperacao<int>([&]() { return clientes_.cadastrarContato(nome, contato); }, -1);
}

int SistemaGestao::cadastrarQuadra(const std::string& nome, const std::string& localizacao,
                                   double precoHora, Categoria categoria,
                                   const TipoQuadra tipos[], int qtdTipos,
                                   TipoPolitica politica) {
    return executarOperacao<int>([&]() {
        return quadras_.cadastrar(nome, localizacao, precoHora, categoria, tipos, qtdTipos, politica);
    }, -1);
}
// ============================================================ clientes ====
bool SistemaGestao::alternarAtivaQuadra(int quadraId) {
    return executarOperacao<bool>([&]() { return quadras_.alternarAtiva(quadraId); }, false);
}

bool SistemaGestao::definirPrecoQuadra(int quadraId, double precoHora) {
    return executarOperacao<bool>([&]() { return quadras_.definirPreco(quadraId, precoHora); }, false);
}

bool SistemaGestao::editarQuadra(int quadraId, const std::string& nome,
                                  const std::string& localizacao, double precoHora) {
    return executarOperacao<bool>([&]() {
        return quadras_.editar(quadraId, nome, localizacao, precoHora);
    }, false);
}
// ============================================================ quadras ====
bool SistemaGestao::excluirQuadra(int quadraId) {
    return executarOperacao<bool>([&]() {
        const Quadra* quadra = buscarQuadra(quadraId);
        if (quadra == nullptr) {
            throw ErroNaoEncontrado("Selecione uma quadra.");
        }

        const std::string nomeQuadra = quadra->getNome();
        const int reservasCanceladas = reservas_.prepararExclusaoQuadra(quadraId);
        const int avaliacoesRemovidas = avaliacoes_.removerDaQuadra(quadraId);
        const int manutencoesRemovidas = manutencoes_.removerDaQuadra(quadraId);
        if (!quadras_.excluir(quadraId)) {
            throw ErroNaoEncontrado("Não foi possível excluir a quadra selecionada.");
        }

        std::string aviso = "Quadra '" + nomeQuadra + "' excluída.";
        if (reservasCanceladas > 0) {
            aviso += " " + std::to_string(reservasCanceladas) +
                     " reserva(s) cancelada(s), com reembolso integral registrado como pendente.";
        }
        if (avaliacoesRemovidas > 0 || manutencoesRemovidas > 0) {
            aviso += " Avaliações e manutenções vinculadas foram removidas.";
        }
        mensagens_.aviso(aviso);
        return true;
    }, false);
}

bool SistemaGestao::definirEstrategiaQuadra(int quadraId, TipoEstrategia tipo) {
    return executarOperacao<bool>([&]() { return quadras_.definirEstrategia(quadraId, tipo); }, false);
}

bool SistemaGestao::desbloquearCliente(int clienteId) {
    return executarOperacao<bool>([&]() { return clientes_.desbloquear(clienteId); }, false);
}

// ============================================================ reservas ====
int SistemaGestao::criarReserva(int clienteId, int quadraId, const std::string& data,
                                int horarioInicio) {
    return executarOperacao<int>([&]() {
        return reservas_.criar(clienteId, quadraId, data, horarioInicio);
    }, -1);
}

int SistemaGestao::criarReserva(int clienteId, int quadraId, const std::string& data,
                                int horarioInicio, int duracao) {
    return executarOperacao<int>([&]() {
        return reservas_.criar(clienteId, quadraId, data, horarioInicio, duracao);
    }, -1);
}

Reserva* SistemaGestao::criarReserva(Cliente& cliente, Quadra& quadra, const std::string& data,
                                     int horarioInicio, int duracaoHoras) {
    return executarOperacao<Reserva*>([&]() {
        return reservas_.criar(cliente, quadra, data, horarioInicio, duracaoHoras);
    }, nullptr);
}

double SistemaGestao::cancelarReserva(int reservaId) {
    return executarOperacao<double>([&]() { return reservas_.cancelar(reservaId); }, -1.0);
}

bool SistemaGestao::cancelarReserva(Reserva& reserva) {
    return executarOperacao<bool>([&]() { return reservas_.cancelar(reserva); }, false);
}

bool SistemaGestao::concluirReserva(int reservaId) {
    return executarOperacao<bool>([&]() { return reservas_.concluir(reservaId); }, false);
}

bool SistemaGestao::registrarFalta(int reservaId) {
    return executarOperacao<bool>([&]() { return reservas_.registrarFalta(reservaId); }, false);
}

int SistemaGestao::contarReservasAtivas() const {
    return reservas_.contarAtivas();
}

const Reserva* SistemaGestao::getReservaAtiva(int indice) const {
    return reservas_.obterAtiva(indice);
}

bool SistemaGestao::verificarDisponibilidade(const Quadra& quadra, const std::string& data,
                                             int horarioInicio, int duracaoHoras) const {
    return reservas_.verificarDisponibilidade(quadra, data, horarioInicio, duracaoHoras);
}

// ========================================================== avaliacoes ====
int SistemaGestao::avaliarReserva(int reservaId, int nota, const std::string& comentario) {
    return executarOperacao<int>([&]() { return avaliacoes_.avaliar(reservaId, nota, comentario); }, -1);
}

int SistemaGestao::avaliarQuadra(int clienteId, int quadraId, int nota,
                                  const std::string& comentario) {
    return executarOperacao<int>([&]() {
        return avaliacoes_.avaliarQuadra(clienteId, quadraId, nota, comentario);
    }, -1);
}

double SistemaGestao::mediaDaQuadra(int quadraId) const {
    return avaliacoes_.mediaDaQuadra(quadraId);
}

int SistemaGestao::contarAvaliacoesDaQuadra(int quadraId) const {
    return avaliacoes_.contarDaQuadra(quadraId);
}

bool SistemaGestao::quadraEmDestaque(int quadraId) const {
    return avaliacoes_.quadraEmDestaque(quadraId);
}

// ========================================================== manutencao ====
int SistemaGestao::registrarManutencao(int quadraId, const std::string& dataInicio,
                                       const std::string& dataFim, const std::string& motivo) {
    return executarOperacao<int>([&]() {
        return manutencoes_.registrar(quadraId, dataInicio, dataFim, motivo);
    }, -1);
}

bool SistemaGestao::encerrarManutencao(int manutencaoId) {
    return executarOperacao<bool>([&]() { return manutencoes_.encerrar(manutencaoId); }, false);
}

bool SistemaGestao::quadraEmManutencao(int quadraId) const {
    return manutencoes_.quadraEmManutencao(quadraId);
}

// ============================================================ consultas ====
int SistemaGestao::getQtdClientes() const {
    return clientes_.quantidade();
}

int SistemaGestao::getQtdQuadras() const {
    return quadras_.quantidade();
}

int SistemaGestao::getQtdReservas() const {
    return reservas_.quantidade();
}

int SistemaGestao::getQtdAvaliacoes() const {
    return avaliacoes_.quantidade();
}

int SistemaGestao::getQtdManutencoes() const {
    return manutencoes_.quantidade();
}

const Cliente* SistemaGestao::getCliente(int indice) const {
    return clientes_.obter(indice);
}

const Quadra* SistemaGestao::getQuadra(int indice) const {
    return quadras_.obter(indice);
}

const Reserva* SistemaGestao::getReserva(int indice) const {
    return reservas_.obter(indice);
}

const Avaliacao* SistemaGestao::getAvaliacao(int indice) const {
    return avaliacoes_.obter(indice);
}

const Manutencao* SistemaGestao::getManutencao(int indice) const {
    return manutencoes_.obter(indice);
}

const Cliente* SistemaGestao::buscarCliente(int id) const {
    return clientes_.achar(id);
}

const Quadra* SistemaGestao::buscarQuadra(int id) const {
    return quadras_.achar(id);
}

const Reserva* SistemaGestao::buscarReserva(int id) const {
    return reservas_.achar(id);
}

std::string SistemaGestao::getUltimoErro() const {
    return mensagens_.getErro();
}

std::string SistemaGestao::getUltimoAviso() const {
    return mensagens_.getAviso();
}

void SistemaGestao::limparMensagens() {
    mensagens_.limpar();
}

// ================================================================ datas ====
bool SistemaGestao::dataValida(const std::string& data) {
    return Data::valida(data);
}

int SistemaGestao::diferencaEmDias(const std::string& de, const std::string& ate) {
    return Data::diferencaEmDias(de, ate);
}
