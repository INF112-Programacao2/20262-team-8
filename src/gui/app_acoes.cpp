#include "gui/app.hpp"

#include <cctype>
#include <string>

// Ações da interface: cada acaoXxx() é chamada por um botão da GUI, valida os campos digitados,
// delega a regra de negócio ao SistemaGestao (sistema_) e mostra o resultado na barra de status.
using namespace ui;

// Funções auxiliares visíveis apenas neste arquivo (namespace anônimo).
namespace {

// Formata um valor como "R$ 12,50" (arredonda para o centavo mais próximo).
std::string dinheiro(double valor) {
    long centavosTotal = static_cast<long>(valor * 100 + 0.5);
    long reais = centavosTotal / 100;
    long centavos = centavosTotal % 100;
    std::string resultado = "R$ " + std::to_string(reais) + ",";
    if (centavos < 10) resultado += "0";
    resultado += std::to_string(centavos);
    return resultado;
}

// Formata com uma casa decimal e vírgula (ex.: 12.5 -> "12,5"), usado no campo de edição de preço.
std::string decimalTexto(double valor) {
    int decimos = static_cast<int>(valor * 10 + 0.5);
    return std::to_string(decimos / 10) + "," + std::to_string(decimos % 10);
}

// Remove espaços nas pontas e converte para minúsculas, para comparar e-mails sem diferenciar formatação.
std::string emailNormalizado(std::string email) {
    while (!email.empty() && std::isspace(static_cast<unsigned char>(email.front()))) {
        email.erase(0, 1);
    }
    while (!email.empty() && std::isspace(static_cast<unsigned char>(email.back()))) {
        email.pop_back();
    }
    for (char& caractere : email) {
        caractere = static_cast<char>(std::tolower(static_cast<unsigned char>(caractere)));
    }
    return email;
}

// Converte "DD/MM/AAAA" para "AAAA-MM-DD". Devolve string vazia se o formato for inválido.
// Só checa o formato; a validade da data em si é conferida por SistemaGestao::dataValida.
std::string dataBrParaIso(const std::string& data) {
    if (data.size() != 10 || data[2] != '/' || data[5] != '/') return "";
    for (int i = 0; i < 10; ++i) {
        if (i == 2 || i == 5) continue;
        if (data[i] < '0' || data[i] > '9') return "";
    }
    return data.substr(6, 4) + "-" + data.substr(3, 2) + "-" + data.substr(0, 2);
}

// Converte texto em inteiro não negativo (só dígitos, até 9 caracteres para não estourar o int).
// Devolve false se o texto for inválido; nesse caso 'resultado' não é alterado.
bool lerInteiro(const std::string& texto, int& resultado) {
    if (texto.empty() || texto.size() > 9) return false;
    int valor = 0;
    for (char caractere : texto) {
        if (caractere < '0' || caractere > '9') return false;
        valor = valor * 10 + (caractere - '0');
    }
    resultado = valor;
    return true;
}

// Converte texto em preço aceitando ponto ou vírgula como separador decimal (ex.: "25,50").
// Só aceita preços maiores que zero.
bool lerPreco(const std::string& texto, double& resultado) {
    double parteInteira = 0.0;
    double parteDecimal = 0.0;
    double escala = 1.0;
    bool depoisDaVirgula = false;
    bool temDigito = false;

    for (char caractere : texto) {
        if (caractere >= '0' && caractere <= '9') {
            temDigito = true;
            if (!depoisDaVirgula) {
                parteInteira = parteInteira * 10.0 + (caractere - '0');
            } else {
                escala /= 10.0;
                parteDecimal += (caractere - '0') * escala;
            }
        } else if (caractere == '.' || caractere == ',') {
            if (depoisDaVirgula) return false;
            depoisDaVirgula = true;
        } else {
            return false;
        }
    }

    resultado = parteInteira + parteDecimal;
    return temDigito && resultado > 0.0;
}

}  // namespace

// Entrada do cliente: reaproveita o cadastro se o e-mail já existir; caso contrário, cria um novo.
void App::acaoAcessarCliente() {
    const std::string nome = cNome_.valor();
    const std::string email = emailNormalizado(cEmail_.valor());
    if (nome.empty() || email.empty()) {
        mensagem("Informe seu nome completo e um e-mail ou telefone para contato.", false);
        return;
    }

    // Reutiliza o cadastro existente quando o e-mail já está registrado.
    for (int i = 0; i < sistema_.getQtdClientes(); ++i) {
        const Cliente* cliente = sistema_.getCliente(i);
        if (emailNormalizado(cliente->getEmail()) == email) {
            if (cliente->getNome() != nome) {
                mensagem("Este e-mail já está associado a outro nome. Confira seus dados.", false);
                return;
            }
            if (cliente->estaBloqueado()) {
                mensagem("Este cadastro está bloqueado por faltas. Procure o gestor.", false);
                return;
            }
            clienteAtualId_ = cliente->getId();
            tela_ = Tela::Quadras;
            modalidadeSelecionada_ = -1;
            atualizarListas();
            mensagem("Bem-vindo(a), " + cliente->getNome() + "!", true);
            return;
        }
    }

    // E-mail ainda não cadastrado: cria o cliente e já o deixa logado.
    int id = sistema_.cadastrarClienteContato(nome, email);
    if (id == -1) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    clienteAtualId_ = id;
    tela_ = Tela::Quadras;
    modalidadeSelecionada_ = -1;
    atualizarListas();
    mensagem("Cadastro criado. Bem-vindo(a), " + nome + "!", true);
}

// Cadastro feito pela tela de Clientes (gestor), sem passar pelo fluxo de acesso.
void App::acaoCadastrarCliente() {
    int id = sistema_.cadastrarCliente(cNome_.valor(), cEmail_.valor());
    if (id == -1) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    cNome_.limpar();
    cEmail_.limpar();
    if (perfil_ == PerfilAcesso::Cliente) clienteAtualId_ = id;
    cNome_.focar(true);
    cEmail_.focar(false);
    atualizarListas();
    mensagem("Cliente cadastrado. ID: " + std::to_string(id), true);
}

// Zera as faltas do cliente selecionado, desbloqueando o cadastro.
void App::acaoDesbloquearCliente() {
    if (!sistema_.desbloquearCliente(cLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagem("Faltas do cliente zeradas.", true);
}

// Lê o formulário de nova quadra/espaço, valida e cadastra.
void App::acaoCadastrarQuadra() {
    // Modalidades marcadas (mesma ordem dos botões)
    const TipoQuadra todas[11] = {TipoQuadra::Futebol, TipoQuadra::Basquete,
                                  TipoQuadra::Volei, TipoQuadra::Tenis,
                                  TipoQuadra::BeachTennis, TipoQuadra::Padel,
                                  TipoQuadra::Handebol, TipoQuadra::Atletismo,
                                  TipoQuadra::Natacao, TipoQuadra::Futsal,
                                  TipoQuadra::FutebolSociety};
    TipoQuadra escolhidas[11];
    int qtdEscolhidas = 0;
    for (int i = 0; i < 11; i++) {
        if (qModalidades_[i].marcado) {
            escolhidas[qtdEscolhidas++] = todas[i];
        }
    }

    // Categoria e política marcadas (a posição do botão é o número no enum)
    Categoria categoria = Categoria::Simples;
    for (int i = 0; i < 4; i++) {
        if (qCategorias_[i].marcado) {
            categoria = static_cast<Categoria>(i);
        }
    }
    TipoPolitica politica = TipoPolitica::Flexivel;
    for (int i = 0; i < 3; i++) {
        if (qPoliticas_[i].marcado) {
            politica = static_cast<TipoPolitica>(i);
        }
    }

    // Validações dos campos de texto
    if (qNome_.valor().empty()) {
        mensagem("O nome da quadra não pode ficar vazio.", false);
        return;
    }
    if (qLocal_.valor().empty()) {
        mensagem("A localização do espaço não pode ficar vazia.", false);
        return;
    }
    double preco = 0;
    if (!lerPreco(qPreco_.valor(), preco)) {
        mensagem("Digite um preço válido maior que zero.", false);
        return;
    }

    int id = sistema_.cadastrarQuadra(qNome_.valor(), qLocal_.valor(), preco, categoria,
                                      escolhidas, qtdEscolhidas, politica);
    if (id == -1) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }

    qNome_.limpar();
    qPreco_.limpar();
    qLocal_.limpar();
    for (int i = 0; i < 11; i++) {
        qModalidades_[i].marcado = false;
    }
    selecionarCategoria(0);
    selecionarPolitica(0);
    atualizarListas();
    mensagem("Espaço cadastrado. ID: " + std::to_string(id), true);
}

// Ativa ou inativa a quadra selecionada.
void App::acaoAlternarQuadra() {
    const Quadra* selecionada = sistema_.buscarQuadra(qLista_.selecionadoId());
    if (selecionada == nullptr) {
        mensagem("Selecione um espaço.", false);
        return;
    }
    // Uma quadra inativa só pode ser reativada depois que a manutenção for encerrada.
    if (!selecionada->isAtiva() && sistema_.quadraEmManutencao(selecionada->getId())) {
        mensagem("Este espaço está em manutenção. Encerre a manutenção antes de reativá-lo.", false);
        return;
    }
    if (!sistema_.alternarAtivaQuadra(qLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    carregarCamposQuadraSelecionada();
    mensagem("Situação do espaço atualizada.", true);
}

// Sincroniza os campos de edição (preço, estratégia e rótulos dos botões) com a quadra selecionada.
// Também cancela qualquer confirmação de exclusão pendente.
void App::carregarCamposQuadraSelecionada() {
    const Quadra* q = sistema_.buscarQuadra(qLista_.selecionadoId());
    qIdEdicaoCarregado_ = q ? q->getId() : -1;
    confirmarExclusaoQuadra_ = false;
    qExcluir_.setRotulo("Excluir espaço");
    if (q == nullptr) {
        qEdNome_.limpar();
        qEdPreco_.limpar();
        qAlternar_.setRotulo("Ativar / inativar");
        selecionarEstrategia(0);
        return;
    }
    qEdNome_.definir(q->getNome());
    qEdPreco_.definir(decimalTexto(q->getPrecoHora()));
    qAlternar_.setRotulo(q->isAtiva() ? "Inativar espaço" : "Ativar espaço");
    const EstrategiaPreco* estrategia = q->getEstrategia();
    const std::string nomeEstrategia = estrategia ? estrategia->getNome() : "Padrão";
    // Converte o nome da estratégia atual no índice do botão correspondente.
    selecionarEstrategia(nomeEstrategia == "Mensalista" ? 1 :
                         (nomeEstrategia == "Horário de pico" ? 2 : 0));
}

// Atualiza o nome da quadra selecionada sem alterar sua localização ou preço.
void App::acaoRenomearQuadra() {
    const int id = qLista_.selecionadoId();
    const Quadra* quadra = sistema_.buscarQuadra(id);
    if (quadra == nullptr) {
        mensagem("Selecione um espaço antes de alterar o nome.", false);
        return;
    }
    if (!sistema_.editarQuadra(id, qEdNome_.valor(), quadra->getLocalizacao(),
                               quadra->getPrecoHora())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    carregarCamposQuadraSelecionada();
    mensagemComAviso("Nome do espaço atualizado.");
}

// Exclusão em dois cliques: o primeiro pede confirmação, o segundo exclui de fato.
void App::acaoExcluirQuadra() {
    const int id = qLista_.selecionadoId();
    if (id < 0) { mensagem("Selecione um espaço para excluir.", false); return; }
    if (!confirmarExclusaoQuadra_) {
        confirmarExclusaoQuadra_ = true;
        qExcluir_.setRotulo("Confirmar exclusão");
        mensagem("Clique novamente em Confirmar exclusão para remover este espaço.", false);
        return;
    }
    if (!sistema_.excluirQuadra(id)) {
        mensagem(sistema_.getUltimoErro(), false);
        confirmarExclusaoQuadra_ = false;
        qExcluir_.setRotulo("Excluir espaço");
        return;
    }
    qLista_.limparSelecao();
    carregarCamposQuadraSelecionada();
    atualizarListas();
    mensagem("Espaço excluído.", true);
}

// Atualiza o preço-base por hora da quadra selecionada.
void App::acaoAtualizarPreco() {
    if (qLista_.selecionadoId() < 0) {
        mensagem("Selecione um espaço antes de atualizar o preço.", false);
        return;
    }
    double preco = 0;
    if (!lerPreco(qEdPreco_.valor(), preco)) {
        mensagem("Digite um novo preço válido para o espaço selecionado.", false);
        return;
    }
    if (!sistema_.definirPrecoQuadra(qLista_.selecionadoId(), preco)) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    carregarCamposQuadraSelecionada();
    mensagemComAviso("Preço-base do espaço atualizado.");
}

// Aplica à quadra selecionada a estratégia de preço marcada (Padrão, Mensalista ou Horário de pico).
void App::acaoAplicarEstrategia() {
    // A posição do botão é o número no enum
    TipoEstrategia tipo = TipoEstrategia::Padrao;
    for (int i = 0; i < 3; i++) {
        if (qEstrategias_[i].marcado) {
            tipo = static_cast<TipoEstrategia>(i);
        }
    }
    if (!sistema_.definirEstrategiaQuadra(qLista_.selecionadoId(), tipo)) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagemComAviso("Estratégia de preço atualizada.");
}

// Cria uma reserva para o cliente logado na quadra selecionada, a partir de data, hora de início e duração.
void App::acaoCriarReserva() {
    if (clienteAtualId_ == -1 || sistema_.buscarCliente(clienteAtualId_) == nullptr) {
        mensagem("Identifique-se novamente para realizar uma reserva.", false);
        return;
    }
    if (sistema_.getQtdQuadras() == 0) {
        mensagem("Ainda não existem espaços cadastrados.", false);
        return;
    }

    int inicio = 0;
    if (!lerInteiro(rHora_.valor(), inicio)) {
        mensagem("Não foi possível criar a reserva: digite o horário de início (0 a 23).", false);
        return;
    }
    int duracao = 1;  // duração em branco = 1 hora
    if (!rDuracao_.valor().empty() && !lerInteiro(rDuracao_.valor(), duracao)) {
        mensagem("Não foi possível criar a reserva: duração inválida.", false);
        return;
    }

    const std::string dataIso = dataBrParaIso(rData_.valor());
    if (dataIso.empty() || !SistemaGestao::dataValida(dataIso)) {
        mensagem("Informe uma data válida no formato DD/MM/AAAA.", false);
        return;
    }
    // Conflitos de horário, quadra inativa etc. são validados pelo sistema e voltam em getUltimoErro().
    int id = sistema_.criarReserva(clienteAtualId_, rQuadras_.selecionadoId(),
                                   dataIso, inicio, duracao);
    if (id == -1) {
        mensagem("Não foi possível criar a reserva: " + sistema_.getUltimoErro(), false);
        return;
    }

    rQuadras_.limparSelecao();
    atualizarListas();
    tela_ = Tela::Quadras;
    const Reserva* reserva = sistema_.buscarReserva(id);
    mensagemComAviso("Reserva criada. Valor total: " + dinheiro(reserva->getValorTotal()) + ".");
}

// Marca a reserva selecionada como concluída.
void App::acaoConcluirReserva() {
    if (!sistema_.concluirReserva(vLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagemComAviso("Reserva concluída.");
}

// Registra falta (no-show) na reserva selecionada; faltas em excesso bloqueiam o cliente.
void App::acaoRegistrarFalta() {
    if (!sistema_.registrarFalta(vLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagemComAviso("Falta registrada.");
}

// Cancela a reserva selecionada. O sistema devolve o valor do reembolso (negativo indica erro).
void App::acaoCancelarReserva() {
    double reembolso = sistema_.cancelarReserva(vLista_.selecionadoId());
    if (reembolso < 0) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagemComAviso("Reserva cancelada. Reembolso: " + dinheiro(reembolso) + ".");
}

// Envia a avaliação (nota de 1 a 5 e comentário) do cliente logado para a quadra selecionada.
void App::acaoAvaliar() {
    int nota = 0;
    if (!lerInteiro(aNota_.valor(), nota)) {
        mensagem("Digite a nota de 1 a 5.", false);
        return;
    }
    int id = sistema_.avaliarQuadra(clienteAtualId_, aQuadras_.selecionadoId(), nota, aComentario_.valor());
    if (id == -1) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    aNota_.limpar();
    aComentario_.limpar();
    atualizarListas();
    mensagemComAviso("Avaliação enviada.");
}

// Agenda um período de manutenção para a quadra selecionada.
void App::acaoRegistrarManutencao() {
    const std::string inicioIso = dataBrParaIso(mInicio_.valor());
    const std::string fimIso = dataBrParaIso(mFim_.valor());
    if (inicioIso.empty() || fimIso.empty()) {
        mensagem("Informe as datas no formato DD/MM/AAAA.", false);
        return;
    }
    if (qLista_.selecionadoId() < 0) {
        mensagem("Selecione uma quadra na lista antes de agendar a manutenção.", false);
        return;
    }
    int id = sistema_.registrarManutencao(qLista_.selecionadoId(), inicioIso,
                                          fimIso, mMotivo_.valor());
    if (id == -1) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    mInicio_.limpar();
    mFim_.limpar();
    mMotivo_.limpar();
    atualizarListas();
    mensagemComAviso("Manutenção registrada.");
}

// Encerra a manutenção selecionada, liberando a quadra para novas reservas.
void App::acaoEncerrarManutencao() {
    if (!sistema_.encerrarManutencao(mLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagem("Manutenção encerrada: o espaço volta a aceitar reservas.", true);
}