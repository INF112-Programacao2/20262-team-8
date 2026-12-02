#include "gui/app.hpp"

using namespace ui;

// ===================================================== funções de apoio ====
namespace {

const unsigned LARGURA_JANELA = 1100;
const unsigned ALTURA_JANELA = 680;
const float LARGURA_LATERAL = 210.f;

// 205.15 -> "R$ 205,15"
std::string dinheiro(double valor) {
    long centavosTotal = (long)(valor * 100 + 0.5);
    long reais = centavosTotal / 100;
    long centavos = centavosTotal % 100;
    std::string texto = "R$ " + std::to_string(reais) + ",";
    if (centavos < 10) {
        texto += "0";
    }
    texto += std::to_string(centavos);
    return texto;
}

// 18 -> "18:00"
std::string horaTexto(int hora) {
    std::string texto = "";
    if (hora < 10) {
        texto += "0";
    }
    texto += std::to_string(hora) + ":00";
    return texto;
}

// 4.5 -> "4,5"
std::string decimalTexto(double valor) {
    int decimos = (int)(valor * 10 + 0.5);
    return std::to_string(decimos / 10) + "," + std::to_string(decimos % 10);
}

// "nota 4,5 (3)" ou "sem avaliações"
std::string notaDaQuadra(const SistemaGestao& sistema, int quadraId) {
    int quantidade = sistema.contarAvaliacoesDaQuadra(quadraId);
    if (quantidade == 0) {
        return "sem avaliações";
    }
    return "nota " + decimalTexto(sistema.mediaDaQuadra(quadraId)) + " (" +
           std::to_string(quantidade) + ")";
}

// Etiquetas que aparecem ao lado do nome da quadra.
std::string etiquetasDaQuadra(const SistemaGestao& sistema, const Quadra* quadra) {
    std::string etiquetas = "";
    if (sistema.quadraEmDestaque(quadra->getId())) {
        etiquetas += "  [DESTAQUE]";
    }
    if (sistema.quadraEmManutencao(quadra->getId())) {
        etiquetas += "  [MANUTENÇÃO]";
    }
    if (!quadra->isAtiva()) {
        etiquetas += "  [INATIVA]";
    }
    return etiquetas;
}

// Converte "12" em 12. Devolve false se o texto estiver vazio ou tiver algo que não é dígito.
bool lerInteiro(const std::string& texto, int& resultado) {
    if (texto.empty() || texto.size() > 9) {
        return false;
    }
    int valor = 0;
    for (int i = 0; i < (int)texto.size(); i++) {
        if (texto[i] < '0' || texto[i] > '9') {
            return false;
        }
        valor = valor * 10 + (texto[i] - '0');
    }
    resultado = valor;
    return true;
}

// Converte "80,50" ou "80.50" em 80.5. Devolve false se for inválido ou menor/igual a zero.
bool lerPreco(const std::string& texto, double& resultado) {
    double parteInteira = 0;
    double parteDecimal = 0;
    double escala = 1;
    bool depoisDaVirgula = false;
    bool temDigito = false;

    for (int i = 0; i < (int)texto.size(); i++) {
        char c = texto[i];
        if (c >= '0' && c <= '9') {
            temDigito = true;
            if (!depoisDaVirgula) {
                parteInteira = parteInteira * 10 + (c - '0');
            } else {
                escala = escala / 10;
                parteDecimal = parteDecimal + (c - '0') * escala;
            }
        } else if (c == '.' || c == ',') {
            if (depoisDaVirgula) {
                return false;  // duas vírgulas
            }
            depoisDaVirgula = true;
        } else {
            return false;
        }
    }

    resultado = parteInteira + parteDecimal;
    return temDigito && resultado > 0;
}

// Divide um texto longo em duas linhas (quebrando em um espaço).
// Devolve a primeira linha e coloca o que sobrou em "resto".
std::string primeiraLinha(const std::string& texto, float larguraMax, std::string& resto) {
    resto = "";
    if (largura(sfStr(texto), 16) <= larguraMax) {
        return texto;
    }
    int corte = -1;
    for (int i = 0; i < (int)texto.size(); i++) {
        if (texto[i] == ' ') {
            if (largura(sfStr(texto.substr(0, i)), 16) <= larguraMax) {
                corte = i;
            } else {
                break;
            }
        }
    }
    if (corte == -1) {
        return texto;  // sem espaço para quebrar: o ajustar() corta com "..."
    }
    resto = texto.substr(corte + 1);
    return texto.substr(0, corte);
}

}  // namespace

// ============================================================ construtor ====
App::App()
    : janela_(sf::VideoMode({LARGURA_JANELA, ALTURA_JANELA}), "Gerenciador de Reservas de Quadras",
              sf::Style::Titlebar | sf::Style::Close),
      tela_(Tela::Clientes),

      // Barra lateral: um botão para cada tela e o campo "data de hoje"
      menu_{Button(Box{15, 110, 180, 44}, "Clientes", cor::painel, cor::borda),
            Button(Box{15, 162, 180, 44}, "Quadras", cor::painel, cor::borda),
            Button(Box{15, 214, 180, 44}, "Nova reserva", cor::painel, cor::borda),
            Button(Box{15, 266, 180, 44}, "Reservas", cor::painel, cor::borda),
            Button(Box{15, 318, 180, 44}, "Avaliações", cor::painel, cor::borda),
            Button(Box{15, 370, 180, 44}, "Manutenção", cor::painel, cor::borda)},
      hojeCampo_({15, 462, 180, 34}, "AAAA-MM-DD", TextField::Filtro::Data, 10),
      horaCampo_({15, 526, 80, 34}, "hh", TextField::Filtro::Inteiro, 2),

      // Tela de clientes
      cNome_({250, 150, 300, 38}, "Nome completo"),
      cEmail_({250, 225, 300, 38}, "email@exemplo.com"),
      cBotao_({250, 285, 300, 42}, "Cadastrar cliente"),
      cDesbloquear_({590, 565, 490, 42}, "Desbloquear cliente selecionado", cor::selecao,
                    sf::Color(66, 130, 190)),
      cLista_({590, 80, 490, 470}, "Nenhum cliente cadastrado."),
      cReservas_({230, 418, 340, 188}, "Sem reservas (selecione um cliente)."),

      // Tela de quadras
      qNome_({250, 124, 300, 32}, "Nome da quadra"),
      qPreco_({250, 178, 140, 32}, "ex: 80,00", TextField::Filtro::Decimal, 10),
      qLocal_({400, 178, 150, 32}, "Ex: Bloco A", TextField::Filtro::Livre, 30),
      qCategorias_{Checkbox(sf::Vector2f(250, 236), "Simples", true),
                   Checkbox(sf::Vector2f(250, 258), "Coberta (+15%)", true),
                   Checkbox(sf::Vector2f(250, 280), "Iluminada (+R$ 10/h após 18h)", true),
                   Checkbox(sf::Vector2f(250, 302), "Premium (coberta + iluminada)", true)},
      qPoliticas_{Checkbox(sf::Vector2f(250, 348), "Flexível (100% até 1 dia antes)", true),
                  Checkbox(sf::Vector2f(250, 370), "Moderada (100% até 3 dias antes)", true),
                  Checkbox(sf::Vector2f(250, 392), "Rígida (50% até 7 dias antes)", true)},
      qModalidades_{Checkbox(sf::Vector2f(250, 438), "Futebol", false, 140),
                    Checkbox(sf::Vector2f(250, 460), "Basquete", false, 140),
                    Checkbox(sf::Vector2f(250, 482), "Vôlei", false, 140),
                    Checkbox(sf::Vector2f(250, 504), "Tênis", false, 140),
                    Checkbox(sf::Vector2f(400, 438), "Beach tennis", false, 150),
                    Checkbox(sf::Vector2f(400, 460), "Padel", false, 150),
                    Checkbox(sf::Vector2f(400, 482), "Handebol", false, 150)},
      qEstrategias_{Checkbox(sf::Vector2f(590, 506), "Padrão", true, 100),
                    Checkbox(sf::Vector2f(700, 506), "Mensalista (-15%)", true, 160),
                    Checkbox(sf::Vector2f(870, 506), "Horário de pico (+20%)", true, 200)},
      qBotao_({250, 558, 300, 38}, "Cadastrar quadra"),
      qAlternar_({840, 558, 240, 38}, "Ativar / inativar quadra", cor::selecao,
                 sf::Color(66, 130, 190)),
      qAplicar_({590, 558, 240, 38}, "Aplicar estratégia", cor::selecao,
                sf::Color(66, 130, 190)),
      qLista_({590, 80, 490, 300}, "Nenhuma quadra cadastrada."),

      // Tela de nova reserva
      rClientes_({230, 110, 410, 200}, "Cadastre um cliente primeiro."),
      rQuadras_({660, 110, 420, 200}, "Cadastre uma quadra primeiro."),
      rData_({230, 370, 170, 38}, "AAAA-MM-DD", TextField::Filtro::Data, 10),
      rHora_({420, 370, 120, 38}, "0 a 23", TextField::Filtro::Inteiro, 2),
      rDuracao_({560, 370, 120, 38}, "horas", TextField::Filtro::Inteiro, 2),
      rBotao_({230, 440, 220, 46}, "Criar reserva"),

      // Tela de reservas
      vLista_({230, 80, 850, 470}, "Nenhuma reserva ainda."),
      vConcluir_({230, 565, 200, 42}, "Concluir reserva"),
      vFalta_({445, 565, 200, 42}, "Registrar falta", cor::aviso, cor::avisoHover),
      vCancelar_({660, 565, 200, 42}, "Cancelar reserva", cor::perigo, cor::perigoHover),

      // Tela de avaliações
      aReservas_({230, 110, 410, 170}, "Nenhuma reserva concluída esperando avaliação."),
      aLista_({660, 110, 420, 170}, "Nenhuma avaliação ainda."),
      aQuadras_({230, 410, 850, 170}, "Nenhuma quadra cadastrada."),
      aNota_({230, 325, 110, 38}, "nota 1-5", TextField::Filtro::Inteiro, 1),
      aComentario_({355, 325, 400, 38}, "Comentário (opcional)", TextField::Filtro::Livre, 80),
      aBotao_({775, 325, 305, 38}, "Enviar avaliação"),

      // Tela de manutenção
      mQuadras_({230, 110, 410, 200}, "Cadastre uma quadra primeiro."),
      mLista_({660, 110, 420, 200}, "Nenhuma manutenção registrada."),
      mInicio_({230, 350, 170, 38}, "Início AAAA-MM-DD", TextField::Filtro::Data, 10),
      mFim_({420, 350, 170, 38}, "Fim AAAA-MM-DD", TextField::Filtro::Data, 10),
      mMotivo_({610, 350, 470, 38}, "Motivo (ex: piso quebrado)", TextField::Filtro::Livre, 60),
      mBotao_({230, 410, 260, 44}, "Registrar manutenção", cor::perigo, cor::perigoHover),
      mEncerrar_({510, 410, 340, 44}, "Encerrar manutenção selecionada", cor::selecao,
                 sf::Color(66, 130, 190)),

      msgOk_(true) {
    janela_.setFramerateLimit(60);
    qCategorias_[0].marcado = true;  // começa em "Simples"
    qPoliticas_[0].marcado = true;   // e política "Flexível"
    qEstrategias_[0].marcado = true;  // estratégia de preço "Padrão"
    hojeCampo_.definir(sistema_.getDataHoje());
    horaCampo_.definir(std::to_string(sistema_.getHoraAgora()));
    atualizarListas();
}

// ============================================================ ciclo principal ====
void App::executar() {
    while (janela_.isOpen()) {
        while (auto evento = janela_.pollEvent()) {
            if (evento->is<sf::Event::Closed>()) {
                janela_.close();
            } else {
                tratarEvento(*evento);
            }
        }
        desenhar();
    }
}

int App::camposDaTela(TextField* campos[]) {
    if (tela_ == Tela::Clientes) {
        campos[0] = &cNome_;
        campos[1] = &cEmail_;
        return 2;
    }
    if (tela_ == Tela::Quadras) {
        campos[0] = &qNome_;
        campos[1] = &qPreco_;
        campos[2] = &qLocal_;
        return 3;
    }
    if (tela_ == Tela::NovaReserva) {
        campos[0] = &rData_;
        campos[1] = &rHora_;
        campos[2] = &rDuracao_;
        return 3;
    }
    if (tela_ == Tela::Avaliacoes) {
        campos[0] = &aNota_;
        campos[1] = &aComentario_;
        return 2;
    }
    if (tela_ == Tela::Manutencao) {
        campos[0] = &mInicio_;
        campos[1] = &mFim_;
        campos[2] = &mMotivo_;
        return 3;
    }
    return 0;
}

void App::selecionarCategoria(int indice) {
    for (int i = 0; i < 4; i++) {
        qCategorias_[i].marcado = (i == indice);
    }
}

void App::selecionarPolitica(int indice) {
    for (int i = 0; i < 3; i++) {
        qPoliticas_[i].marcado = (i == indice);
    }
}

void App::selecionarEstrategia(int indice) {
    for (int i = 0; i < 3; i++) {
        qEstrategias_[i].marcado = (i == indice);
    }
}

void App::tratarEvento(const sf::Event& e) {
    TextField* campos[3];

    // Clique no menu lateral troca de tela
    for (int i = 0; i < 6; i++) {
        if (menu_[i].clique(e)) {
            int qtd = camposDaTela(campos);
            for (int k = 0; k < qtd; k++) {
                campos[k]->focar(false);
            }
            tela_ = static_cast<Tela>(i);
        }
    }

    // Campo "data de hoje": vale para todas as telas
    hojeCampo_.tratar(e);
    horaCampo_.tratar(e);

    // Tab passa para o próximo campo de texto
    const auto* tecla = e.getIf<sf::Event::KeyPressed>();
    if (tecla != nullptr && tecla->code == sf::Keyboard::Key::Tab) {
        int qtd = camposDaTela(campos);
        for (int i = 0; i < qtd; i++) {
            if (campos[i]->focado()) {
                campos[i]->focar(false);
                int proximo = (i + 1) % qtd;
                if (tecla->shift) {
                    proximo = (i + qtd - 1) % qtd;
                }
                campos[proximo]->focar(true);
                break;
            }
        }
    }

    if (tela_ == Tela::Clientes) {
        cNome_.tratar(e);
        if (cEmail_.tratar(e)) {
            acaoCadastrarCliente();
        }
        int clienteAntes = cLista_.selecionadoId();
        cLista_.tratar(e);
        if (cLista_.selecionadoId() != clienteAntes) {
            atualizarReservasDoCliente();  // trocou o cliente selecionado
        }
        if (cBotao_.clique(e)) {
            acaoCadastrarCliente();
        }
        if (cDesbloquear_.clique(e)) {
            acaoDesbloquearCliente();
        }
    } else if (tela_ == Tela::Quadras) {
        qNome_.tratar(e);
        qPreco_.tratar(e);
        if (qLocal_.tratar(e)) {
            acaoCadastrarQuadra();
        }
        for (int i = 0; i < 4; i++) {
            if (qCategorias_[i].clique(e)) {
                selecionarCategoria(i);
            }
        }
        for (int i = 0; i < 3; i++) {
            if (qPoliticas_[i].clique(e)) {
                selecionarPolitica(i);
            }
        }
        for (int i = 0; i < 7; i++) {
            if (qModalidades_[i].clique(e)) {
                qModalidades_[i].marcado = !qModalidades_[i].marcado;
            }
        }
        for (int i = 0; i < 3; i++) {
            if (qEstrategias_[i].clique(e)) {
                selecionarEstrategia(i);
            }
        }
        qLista_.tratar(e);
        if (qBotao_.clique(e)) {
            acaoCadastrarQuadra();
        }
        if (qAlternar_.clique(e)) {
            acaoAlternarQuadra();
        }
        if (qAplicar_.clique(e)) {
            acaoAplicarEstrategia();
        }
    } else if (tela_ == Tela::NovaReserva) {
        rClientes_.tratar(e);
        rQuadras_.tratar(e);
        rData_.tratar(e);
        rHora_.tratar(e);
        if (rDuracao_.tratar(e)) {
            acaoCriarReserva();
        }
        if (rBotao_.clique(e)) {
            acaoCriarReserva();
        }
    } else if (tela_ == Tela::Reservas) {
        vLista_.tratar(e);
        if (vConcluir_.clique(e)) {
            acaoConcluirReserva();
        }
        if (vFalta_.clique(e)) {
            acaoRegistrarFalta();
        }
        if (vCancelar_.clique(e)) {
            acaoCancelarReserva();
        }
    } else if (tela_ == Tela::Avaliacoes) {
        aReservas_.tratar(e);
        aLista_.tratar(e);
        aQuadras_.tratar(e);
        aNota_.tratar(e);
        if (aComentario_.tratar(e)) {
            acaoAvaliar();
        }
        if (aBotao_.clique(e)) {
            acaoAvaliar();
        }
    } else {
        mQuadras_.tratar(e);
        mLista_.tratar(e);
        mInicio_.tratar(e);
        mFim_.tratar(e);
        if (mMotivo_.tratar(e)) {
            acaoRegistrarManutencao();
        }
        if (mBotao_.clique(e)) {
            acaoRegistrarManutencao();
        }
        if (mEncerrar_.clique(e)) {
            acaoEncerrarManutencao();
        }
    }

    // Se a data de hoje digitada é válida e mudou, o sistema passa a usá-la.
    std::string hoje = hojeCampo_.valor();
    if (SistemaGestao::dataValida(hoje) && hoje != sistema_.getDataHoje()) {
        sistema_.definirDataHoje(hoje);
        atualizarListas();
    }

    // O mesmo vale para a hora de agora (0 a 23).
    int hora = 0;
    if (lerInteiro(horaCampo_.valor(), hora) && hora <= 23 && hora != sistema_.getHoraAgora()) {
        sistema_.definirHoraAgora(hora);
    }
}

// ================================================================== ações ====
void App::mensagem(const std::string& texto, bool sucesso) {
    msg_ = texto;
    msgOk_ = sucesso;
    msgRelogio_.restart();
}

// Mostra o texto + o aviso do sistema (explica o que mudou em outras classes).
void App::mensagemComAviso(const std::string& texto) {
    std::string completa = texto;
    if (!sistema_.getUltimoAviso().empty()) {
        completa += " " + sistema_.getUltimoAviso();
    }
    mensagem(completa, true);
}

void App::acaoCadastrarCliente() {
    int id = sistema_.cadastrarCliente(cNome_.valor(), cEmail_.valor());
    if (id == -1) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    cNome_.limpar();
    cEmail_.limpar();
    cNome_.focar(true);
    cEmail_.focar(false);
    atualizarListas();
    mensagem("Cliente cadastrado. ID: " + std::to_string(id), true);
}

void App::acaoDesbloquearCliente() {
    if (!sistema_.desbloquearCliente(cLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagem("Faltas do cliente zeradas.", true);
}

void App::acaoCadastrarQuadra() {
    // Modalidades marcadas (mesma ordem dos botões)
    const TipoQuadra todas[7] = {TipoQuadra::Futebol,      TipoQuadra::Basquete,
                                 TipoQuadra::Volei,        TipoQuadra::Tenis,
                                 TipoQuadra::BeachTennis,  TipoQuadra::Padel,
                                 TipoQuadra::Handebol};
    TipoQuadra escolhidas[7];
    int qtdEscolhidas = 0;
    for (int i = 0; i < 7; i++) {
        if (qModalidades_[i].marcado) {
            escolhidas[qtdEscolhidas] = todas[i];
            qtdEscolhidas++;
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

    if (qNome_.valor().empty()) {
        mensagem("O nome da quadra não pode ficar vazio.", false);
        return;
    }
    if (qLocal_.valor().empty()) {
        mensagem("A localização da quadra não pode ficar vazia.", false);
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
    for (int i = 0; i < 7; i++) {
        qModalidades_[i].marcado = false;
    }
    selecionarCategoria(0);
    selecionarPolitica(0);
    atualizarListas();
    mensagem("Quadra cadastrada. ID: " + std::to_string(id), true);
}

void App::acaoAlternarQuadra() {
    if (!sistema_.alternarAtivaQuadra(qLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagem("Situação da quadra atualizada.", true);
}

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

void App::acaoCriarReserva() {
    if (sistema_.getQtdClientes() == 0 || sistema_.getQtdQuadras() == 0) {
        mensagem("Não foi possível criar a reserva: cadastre ao menos um cliente e uma quadra.",
                 false);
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

    int id = sistema_.criarReserva(rClientes_.selecionadoId(), rQuadras_.selecionadoId(),
                                   rData_.valor(), inicio, duracao);
    if (id == -1) {
        mensagem("Não foi possível criar a reserva: " + sistema_.getUltimoErro(), false);
        return;
    }

    atualizarListas();
    const Reserva* reserva = sistema_.buscarReserva(id);
    mensagemComAviso("Reserva criada. Valor total: " + dinheiro(reserva->getValorTotal()) + ".");
}

void App::acaoConcluirReserva() {
    if (!sistema_.concluirReserva(vLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagemComAviso("Reserva concluída.");
}

void App::acaoRegistrarFalta() {
    if (!sistema_.registrarFalta(vLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagemComAviso("Falta registrada.");
}

void App::acaoCancelarReserva() {
    double reembolso = sistema_.cancelarReserva(vLista_.selecionadoId());
    if (reembolso < 0) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagemComAviso("Reserva cancelada. Reembolso: " + dinheiro(reembolso) + ".");
}

void App::acaoAvaliar() {
    int nota = 0;
    if (!lerInteiro(aNota_.valor(), nota)) {
        mensagem("Digite a nota de 1 a 5.", false);
        return;
    }
    int id = sistema_.avaliarReserva(aReservas_.selecionadoId(), nota, aComentario_.valor());
    if (id == -1) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    aNota_.limpar();
    aComentario_.limpar();
    atualizarListas();
    mensagemComAviso("Avaliação enviada.");
}

void App::acaoRegistrarManutencao() {
    int id = sistema_.registrarManutencao(mQuadras_.selecionadoId(), mInicio_.valor(),
                                          mFim_.valor(), mMotivo_.valor());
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

void App::acaoEncerrarManutencao() {
    if (!sistema_.encerrarManutencao(mLista_.selecionadoId())) {
        mensagem(sistema_.getUltimoErro(), false);
        return;
    }
    atualizarListas();
    mensagem("Manutenção encerrada: a quadra volta a aceitar reservas.", true);
}

// Recria o texto de todas as listas a partir dos dados do sistema.
void App::atualizarListas() {
    // ----- Clientes (tela de clientes e tela de nova reserva)
    cLista_.comecar();
    rClientes_.comecar();
    for (int i = 0; i < sistema_.getQtdClientes(); i++) {
        const Cliente* c = sistema_.getCliente(i);
        std::string linha = "#" + std::to_string(c->getId()) + "   " + c->getNome() + "   |   " +
                            c->getEmail();
        if (c->getFaltas() > 0) {
            linha += "   |   faltas: " + std::to_string(c->getFaltas());
        }
        if (c->getDescontoProximaReserva() > 0) {
            linha += "   |   cupom " + std::to_string(c->getDescontoProximaReserva()) + "%";
        }
        if (c->estaBloqueado()) {
            linha += "   [BLOQUEADO]";
        }
        cLista_.adicionar(linha, c->getId());
        rClientes_.adicionar(linha, c->getId());
    }
    cLista_.terminar();
    rClientes_.terminar();

    // ----- Quadras (versão completa, curta e de avaliação)
    qLista_.comecar();
    rQuadras_.comecar();
    mQuadras_.comecar();
    aQuadras_.comecar();
    for (int i = 0; i < sistema_.getQtdQuadras(); i++) {
        const Quadra* q = sistema_.getQuadra(i);
        std::string categoria = q->getCategoria();
        std::string categoriaCurta = categoria.substr(0, categoria.find(' '));
        std::string etiquetas = etiquetasDaQuadra(sistema_, q);
        std::string id = "#" + std::to_string(q->getId()) + "  ";

        std::string completa = id + q->getNome() + etiquetas + "  |  " +
                               dinheiro(q->getPrecoHora()) + "/h  |  " + categoriaCurta + "  |  " +
                               q->getPolitica()->getNome();
        std::string curta = id + q->getNome() + "  |  " + dinheiro(q->getPrecoHora()) + "/h" +
                            etiquetas;
        std::string avaliacao = id + q->getNome() + "  |  " + notaDaQuadra(sistema_, q->getId()) +
                                "  |  reclamações: " + std::to_string(q->getReclamacoes()) +
                                etiquetas;
        qLista_.adicionar(completa, q->getId());
        rQuadras_.adicionar(curta, q->getId());
        mQuadras_.adicionar(curta, q->getId());
        aQuadras_.adicionar(avaliacao, q->getId());
    }
    qLista_.terminar();
    rQuadras_.terminar();
    mQuadras_.terminar();
    aQuadras_.terminar();

    // ----- Reservas (todas, com status) e reservas esperando avaliação
    vLista_.comecar();
    aReservas_.comecar();
    for (int i = 0; i < sistema_.getQtdReservas(); i++) {
        const Reserva* r = sistema_.getReserva(i);
        const Cliente* c = r->getCliente();
        std::string nomeCliente = "?";
        if (c != nullptr) {
            nomeCliente = c->getNome();
        }
        std::string quando = "#" + std::to_string(r->getId()) + "   " + r->getDataReserva() + "   " +
                             horaTexto(r->getHorarioInicio()) + "-" +
                             horaTexto(r->getHorarioFim());

        std::string linha = quando + "  |  " + r->getQuadra()->getNome() + "  |  " + nomeCliente +
                            "  |  " + dinheiro(r->getValorTotal());
        if (r->getDesconto() > 0) {
            linha += " (cupom " + std::to_string(r->getDesconto()) + "%)";
        }
        linha += "  |  " + r->getStatusTexto();
        if (r->getStatus() == StatusReserva::Cancelada) {
            linha += " (reembolso " + dinheiro(r->getReembolso()) + ")";
        }
        vLista_.adicionar(linha, r->getId());

        if (r->getStatus() == StatusReserva::Concluida && !r->foiAvaliada()) {
            aReservas_.adicionar(quando + "   |   " + r->getQuadra()->getNome() + "   |   " +
                                     nomeCliente,
                                 r->getId());
        }
    }
    vLista_.terminar();
    aReservas_.terminar();

    // ----- Avaliações recebidas
    aLista_.comecar();
    for (int i = 0; i < sistema_.getQtdAvaliacoes(); i++) {
        const Avaliacao* a = sistema_.getAvaliacao(i);
        const Quadra* q = sistema_.buscarQuadra(a->getQuadraId());
        const Cliente* c = sistema_.buscarCliente(a->getClienteId());
        std::string linha = "reserva #" + std::to_string(a->getReservaId()) + "  |  nota " +
                            std::to_string(a->getNota()) + "  |  " + q->getNome();
        if (!a->getComentario().empty()) {
            linha += "  |  " + a->getComentario();
        }
        linha += "  |  " + c->getNome();
        aLista_.adicionar(linha, a->getId());
    }
    aLista_.terminar();

    // ----- Manutenções
    mLista_.comecar();
    for (int i = 0; i < sistema_.getQtdManutencoes(); i++) {
        const Manutencao* m = sistema_.getManutencao(i);
        const Quadra* q = sistema_.buscarQuadra(m->getQuadraId());
        std::string situacao = "ENCERRADA";
        if (m->estaAberta()) {
            situacao = "ABERTA";
        }
        mLista_.adicionar("#" + std::to_string(m->getId()) + "  " + q->getNome() + "  |  " +
                              m->getDataInicio() + " a " + m->getDataFim() + "  |  " +
                              m->getMotivo() + "  |  " + situacao,
                          m->getId());
    }
    mLista_.terminar();

    atualizarReservasDoCliente();
}

// Reservas do cliente selecionado na tela de clientes (lidas da lista do próprio Cliente).
void App::atualizarReservasDoCliente() {
    cReservas_.comecar();
    const Cliente* c = sistema_.buscarCliente(cLista_.selecionadoId());
    if (c != nullptr) {
        for (int i = 0; i < c->getQtdReservas(); i++) {
            const Reserva* r = c->getReserva(i);
            if (r == nullptr) {
                continue;
            }
            cReservas_.adicionar("#" + std::to_string(r->getId()) + "  " + r->getDataReserva() +
                                     "  " + horaTexto(r->getHorarioInicio()) + "  |  " +
                                     r->getStatusTexto() + "  |  " + r->getQuadra()->getNome(),
                                 r->getId());
        }
    }
    cReservas_.terminar();
}

// ================================================================== desenho ====
void App::desenhar() {
    janela_.clear(cor::fundo);
    desenharLateral();
    if (tela_ == Tela::Clientes) {
        desenharClientes();
    } else if (tela_ == Tela::Quadras) {
        desenharQuadras();
    } else if (tela_ == Tela::NovaReserva) {
        desenharNovaReserva();
    } else if (tela_ == Tela::Reservas) {
        desenharReservas();
    } else if (tela_ == Tela::Avaliacoes) {
        desenharAvaliacoes();
    } else {
        desenharManutencao();
    }
    desenharStatus();
    janela_.display();
}

void App::desenharLateral() {
    retangulo(janela_, {0, 0, LARGURA_LATERAL, float(ALTURA_JANELA)}, cor::lateral);
    texto(janela_, "Reservas", 26, 20, 24, cor::texto, true);
    texto(janela_, "de Quadras", 16, 22, 62, cor::textoFraco);

    for (int i = 0; i < 6; i++) {
        menu_[i].setMarcado(i == static_cast<int>(tela_));  // destaca a tela atual
        menu_[i].desenhar(janela_);
    }

    texto(janela_, "Data de hoje", 14, 17, 440, cor::textoFraco);
    hojeCampo_.desenhar(janela_, relogio_);
    texto(janela_, "Hora de agora (0 a 23)", 14, 17, 504, cor::textoFraco);
    horaCampo_.desenhar(janela_, relogio_);

    texto(janela_, "Clientes: " + std::to_string(sistema_.getQtdClientes()), 14, 20, 582,
          cor::textoFraco);
    texto(janela_, "Quadras: " + std::to_string(sistema_.getQtdQuadras()), 14, 20, 606,
          cor::textoFraco);
    texto(janela_, "Reservas ativas: " + std::to_string(sistema_.contarReservasAtivas()), 14, 20,
          630, cor::textoFraco);
}

void App::desenharClientes() {
    texto(janela_, "Clientes", 26, 230, 24, cor::texto, true);
    retangulo(janela_, {230, 80, 340, 270}, cor::painel);
    texto(janela_, "Novo cliente", 18, 250, 95, cor::texto, true);
    texto(janela_, "Nome", 14, 250, 128, cor::textoFraco);
    texto(janela_, "E-mail", 14, 250, 203, cor::textoFraco);
    cNome_.desenhar(janela_, relogio_);
    cEmail_.desenhar(janela_, relogio_);
    cBotao_.desenhar(janela_);
    cLista_.desenhar(janela_);
    cDesbloquear_.desenhar(janela_);
    texto(janela_, "3 faltas sem aviso bloqueiam o cliente.", 14, 250, 365, cor::textoFraco);
    texto(janela_, "Reservas do cliente selecionado", 15, 230, 394, cor::textoFraco);
    cReservas_.desenhar(janela_);
}

void App::desenharQuadras() {
    texto(janela_, "Quadras", 26, 230, 24, cor::texto, true);
    retangulo(janela_, {230, 80, 340, 526}, cor::painel);
    texto(janela_, "Nova quadra", 18, 250, 86, cor::texto, true);
    texto(janela_, "Nome", 14, 250, 106, cor::textoFraco);
    texto(janela_, "Preço por hora (R$)", 14, 250, 160, cor::textoFraco);
    texto(janela_, "Localização", 14, 400, 160, cor::textoFraco);
    qNome_.desenhar(janela_, relogio_);
    qPreco_.desenhar(janela_, relogio_);
    qLocal_.desenhar(janela_, relogio_);

    texto(janela_, "Categoria", 14, 250, 216, cor::textoFraco);
    for (int i = 0; i < 4; i++) {
        qCategorias_[i].desenhar(janela_);
    }
    texto(janela_, "Política de cancelamento", 14, 250, 328, cor::textoFraco);
    for (int i = 0; i < 3; i++) {
        qPoliticas_[i].desenhar(janela_);
    }
    texto(janela_, "Modalidades (ao menos uma)", 14, 250, 418, cor::textoFraco);
    for (int i = 0; i < 7; i++) {
        qModalidades_[i].desenhar(janela_);
    }

    qBotao_.desenhar(janela_);
    qLista_.desenhar(janela_);
    qAlternar_.desenhar(janela_);
    qAplicar_.desenhar(janela_);

    // Estratégia de preço (Strategy): vale para a quadra selecionada na lista
    texto(janela_, "Estratégia de preço (vale para as próximas reservas)", 14, 590, 484,
          cor::textoFraco);
    for (int i = 0; i < 3; i++) {
        qEstrategias_[i].desenhar(janela_);
    }

    // Detalhes da quadra selecionada na lista
    retangulo(janela_, {590, 386, 490, 88}, cor::painel);
    const Quadra* q = sistema_.buscarQuadra(qLista_.selecionadoId());
    if (q == nullptr) {
        texto(janela_, "Clique em uma quadra para ver os detalhes.", 14, 602, 420, cor::textoFraco);
    } else {
        texto(janela_, "Local: " + q->getLocalizacao() + "  |  " +
                           notaDaQuadra(sistema_, q->getId()) + "  |  reclamações: " +
                           std::to_string(q->getReclamacoes()),
              13, 602, 392, cor::texto);
        sf::Text tipos = criarTexto(
            ajustar(sfStr("Modalidades: " + q->tiposComoTexto()), 13, 466), 13);
        tipos.setFillColor(cor::texto);
        tipos.setPosition({602, 412});
        janela_.draw(tipos);
        texto(janela_, "Cancelamento " + q->getPolitica()->getNome() + ": " +
                           q->getPolitica()->getDescricao(),
              13, 602, 432, cor::textoFraco);
        texto(janela_, "Preço: " + q->getEstrategia()->getNome() + " (" +
                           q->getEstrategia()->getDescricao() + ")",
              13, 602, 452, cor::textoFraco);
    }
}

void App::desenharNovaReserva() {
    texto(janela_, "Nova reserva", 26, 230, 24, cor::texto, true);
    texto(janela_, "1. Escolha o cliente", 15, 230, 82, cor::textoFraco);
    texto(janela_, "2. Escolha a quadra", 15, 660, 82, cor::textoFraco);
    rClientes_.desenhar(janela_);
    rQuadras_.desenhar(janela_);

    texto(janela_, "3. Data, horário e duração", 15, 230, 328, cor::textoFraco);
    texto(janela_, "Data", 14, 230, 348, cor::textoFraco);
    texto(janela_, "Início (hora)", 14, 420, 348, cor::textoFraco);
    texto(janela_, "Duração (h)", 14, 560, 348, cor::textoFraco);
    rData_.desenhar(janela_, relogio_);
    rHora_.desenhar(janela_, relogio_);
    rDuracao_.desenhar(janela_, relogio_);

    // Valor estimado ao vivo (usa o polimorfismo de Quadra::calcularValorReserva)
    std::string estimado = "Valor estimado: -";
    std::string cupom = "";
    const Quadra* quadra = sistema_.buscarQuadra(rQuadras_.selecionadoId());
    const Cliente* cliente = sistema_.buscarCliente(rClientes_.selecionadoId());
    int inicio = 0;
    int duracao = 1;
    bool inicioOk = lerInteiro(rHora_.valor(), inicio);
    if (!rDuracao_.valor().empty()) {
        lerInteiro(rDuracao_.valor(), duracao);
    }
    if (quadra != nullptr && inicioOk && inicio <= 23 && duracao >= 1 && inicio + duracao <= 24) {
        double valor = quadra->calcularValorReserva(duracao, inicio);
        if (cliente != nullptr && cliente->getDescontoProximaReserva() > 0) {
            int desconto = cliente->getDescontoProximaReserva();
            valor = valor * (100 - desconto) / 100.0;
            cupom = "Cupom de " + std::to_string(desconto) + "% será aplicado.";
        }
        estimado = "Valor estimado: " + dinheiro(valor);
    }
    texto(janela_, estimado, 20, 710, 376, cor::ok, true);
    texto(janela_, cupom, 15, 710, 408, cor::ok);

    rBotao_.desenhar(janela_);
    texto(janela_,
          "Duração em branco = 1 hora.  Não dá para reservar datas passadas, quadra em manutenção ou inativa,",
          14, 230, 505, cor::textoFraco);
    texto(janela_, "nem cliente bloqueado. A quadra também não pode ter dois horários sobrepostos no mesmo dia.",
          14, 230, 525, cor::textoFraco);
}

void App::desenharReservas() {
    texto(janela_, "Reservas", 26, 230, 24, cor::texto, true);
    texto(janela_,
          "Concluir e Registrar falta só valem para reservas que já começaram (veja a data e a hora na lateral).",
          13, 230, 57, cor::textoFraco);
    vLista_.desenhar(janela_);
    vConcluir_.desenhar(janela_);
    vFalta_.desenhar(janela_);
    vCancelar_.desenhar(janela_);
}

void App::desenharAvaliacoes() {
    texto(janela_, "Avaliações", 26, 230, 24, cor::texto, true);
    texto(janela_, "1. Escolha a reserva concluída", 15, 230, 82, cor::textoFraco);
    texto(janela_, "Avaliações recebidas", 15, 660, 82, cor::textoFraco);
    aReservas_.desenhar(janela_);
    aLista_.desenhar(janela_);

    texto(janela_, "2. Dê a nota e, se quiser, um comentário", 15, 230, 295, cor::textoFraco);
    aNota_.desenhar(janela_, relogio_);
    aComentario_.desenhar(janela_, relogio_);
    aBotao_.desenhar(janela_);

    texto(janela_, "Quadras: nota média e situação", 15, 230, 385, cor::textoFraco);
    aQuadras_.desenhar(janela_);
    texto(janela_,
          "Nota 1 ou 2: o cliente ganha cupom de 15%. Com 3 reclamações a quadra entra em revisão (inativa).",
          13, 230, 588, cor::textoFraco);
    texto(janela_, "Destaque: nota média de 4,5 ou mais com pelo menos 3 avaliações.", 13, 230, 602,
          cor::textoFraco);
}

void App::desenharManutencao() {
    texto(janela_, "Manutenção de quadras", 26, 230, 24, cor::texto, true);
    texto(janela_, "1. Escolha a quadra", 15, 230, 82, cor::textoFraco);
    texto(janela_, "Manutenções registradas", 15, 660, 82, cor::textoFraco);
    mQuadras_.desenhar(janela_);
    mLista_.desenhar(janela_);

    texto(janela_, "2. Período e motivo", 15, 230, 322, cor::textoFraco);
    mInicio_.desenhar(janela_, relogio_);
    mFim_.desenhar(janela_, relogio_);
    mMotivo_.desenhar(janela_, relogio_);
    mBotao_.desenhar(janela_);
    mEncerrar_.desenhar(janela_);

    texto(janela_, "Ao registrar: a quadra deixa de aceitar reservas nesse período e as reservas", 14,
          230, 480, cor::textoFraco);
    texto(janela_, "confirmadas dentro do período são canceladas com reembolso total; os clientes ganham cupom de 10%.",
          14, 230, 500, cor::textoFraco);
}

// A mensagem some sozinha depois de 8 segundos. Se for longa, usa duas linhas.
void App::desenharStatus() {
    if (msg_.empty()) {
        return;
    }
    if (msgRelogio_.getElapsedTime().asSeconds() > 8.f) {
        msg_ = "";
        return;
    }
    retangulo(janela_, {230, 620, 850, 52}, cor::painel);
    retangulo(janela_, {230, 620, 5, 52}, msgOk_ ? cor::ok : cor::erro);

    sf::Color corTexto = msgOk_ ? cor::ok : cor::erro;
    std::string resto;
    std::string linha1 = primeiraLinha(msg_, 820, resto);
    if (resto.empty()) {
        sf::Text t = criarTexto(ajustar(sfStr(linha1), 16, 820), 16);
        t.setFillColor(corTexto);
        t.setPosition({248, 635});
        janela_.draw(t);
    } else {
        sf::Text t1 = criarTexto(sfStr(linha1), 16);
        t1.setFillColor(corTexto);
        t1.setPosition({248, 626});
        janela_.draw(t1);
        sf::Text t2 = criarTexto(ajustar(sfStr(resto), 16, 820), 16);
        t2.setFillColor(corTexto);
        t2.setPosition({248, 647});
        janela_.draw(t2);
    }
}
