#include "gui/app.hpp"
#include "sistema/excecoes.hpp"
#include "sistema/relogio.hpp"
#include <exception>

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

// Descricao legivel da politica para exibir nos cartoes e telas de detalhes.
std::string politicaDaQuadra(const Quadra& quadra) {
    const PoliticaCancelamento* politica = quadra.getPolitica();
    if (politica == nullptr) return "Não definida";
    return politica->getNome() + " (" + politica->getDescricao() + ")";
}

// Converte AAAA-MM-DD em DD/MM/AAAA para exibir na tela. Se o formato não bater, devolve o texto como veio.
std::string dataIsoParaBr(const std::string& data) {
    if (data.size() == 10 && data[4] == '-' && data[7] == '-') {
        return data.substr(8, 2) + "/" + data.substr(5, 2) + "/" + data.substr(0, 4);
    }
    return data;
}

// Converte DD/MM/AAAA (o que o usuário digita) em AAAA-MM-DD (o formato interno).
// Devolve "" se o formato estiver errado; a existência da data é conferida depois, pelo sistema.
std::string dataBrParaIso(const std::string& data) {
    if (data.size() != 10 || data[2] != '/' || data[5] != '/') return "";
    for (int i = 0; i < 10; ++i) {
        if (i == 2 || i == 5) continue;
        if (data[i] < '0' || data[i] > '9') return "";
    }
    return data.substr(6, 4) + "-" + data.substr(3, 2) + "-" + data.substr(0, 2);
}

// Converte "12" em 12. Devolve false se o texto estiver vazio, tiver mais de 9 caracteres ou
// algo que não seja dígito (assim o int nunca estoura).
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
// Divide um texto longo em duas linhas (quebrando em um espaço).
// Devolve a primeira linha e coloca o que sobrou em "resto".
}  // namespace

// ============================================================ construtor ====
App::App()
    : janela_(sf::VideoMode({LARGURA_JANELA, ALTURA_JANELA}), "Sistema de Reservas Esportivas",
              sf::Style::Titlebar | sf::Style::Close),
      tela_(Tela::Inicio),
      perfil_(PerfilAcesso::Nenhum),
      clienteAtualId_(-1),
      modalidadeSelecionada_(-1),

      // Barra lateral: um botão para cada tela e o campo da data atual
      menu_{Button(Box{15, 110, 180, 40}, "Espaços esportivos", cor::painel, cor::borda),
            Button(Box{15, 156, 180, 40}, "Cadastrar espaço", cor::painel, cor::borda),
            Button(Box{15, 202, 180, 40}, "Reservas", cor::painel, cor::borda),
            Button(Box{15, 248, 180, 40}, "Avaliações", cor::painel, cor::borda),
            Button(Box{15, 294, 180, 40}, "Clientes", cor::painel, cor::borda),
            Button(Box{15, 340, 180, 40}, "Voltar ao início", cor::painel, cor::borda),
            Button(Box{15, 386, 180, 40}, "", cor::painel, cor::borda)},
      inicioCliente_({175, 245, 750, 100}, "", cor::painel, cor::selecao),
      inicioGestor_({175, 365, 750, 100}, "", cor::painel, cor::selecao),
      modalidadeBotoes_{
          Button(Box{230, 125, 260, 132}, "", cor::painel, cor::selecao),
          Button(Box{510, 125, 260, 132}, "", cor::painel, cor::selecao),
          Button(Box{790, 125, 260, 132}, "", cor::painel, cor::selecao),
          Button(Box{230, 280, 260, 132}, "", cor::painel, cor::selecao),
          Button(Box{510, 280, 260, 132}, "", cor::painel, cor::selecao),
          Button(Box{790, 280, 260, 132}, "", cor::painel, cor::selecao),
          Button(Box{510, 435, 260, 132}, "", cor::painel, cor::selecao)},
      dataCampo_({15, 465, 180, 34}, "DD/MM/AAAA", TextField::Filtro::Data, 10),
      horaCampo_({15, 529, 80, 34}, "hh", TextField::Filtro::Inteiro, 2),

      // Tela de clientes
      cNome_({350, 290, 400, 42}, "Nome completo"),
      cEmail_({350, 390, 400, 42}, "E-mail ou telefone", TextField::Filtro::Livre, 60),
      cBotao_({350, 470, 400, 48}, "Cadastrar cliente", cor::destaque, cor::destaqueHover),
      cVoltar_({350, 530, 400, 42}, "Voltar", cor::painel, cor::selecao),
      cDesbloquear_({230, 565, 330, 42}, "Desbloquear cliente", cor::selecao,
                    cor::destaqueHover),
      cLista_({230, 100, 850, 440}, "Nenhum cliente cadastrado."),
      cReservas_({230, 418, 340, 188}, "Sem reservas (selecione um cliente)."),

      // Tela de quadras
      qNome_({250, 124, 300, 32}, "Nome do espaço"),
      qPreco_({250, 178, 140, 32}, "ex: 80,00", TextField::Filtro::Decimal, 10),
      qLocal_({400, 178, 150, 32}, "Ex: Bloco A", TextField::Filtro::Livre, 30),
      qEdNome_({230, 184, 240, 36}, "Nome do espaço", TextField::Filtro::Livre, 120),
      qEdPreco_({230, 280, 180, 36}, "Novo preço/hora", TextField::Filtro::Decimal, 10),
      qIdEdicaoCarregado_(-1),
      confirmarExclusaoQuadra_(false),
      qCategorias_{Checkbox(sf::Vector2f(250, 236), "Simples (descoberta, sem iluminação)", true),
                   Checkbox(sf::Vector2f(250, 258), "Coberta (+15%)", true),
                   Checkbox(sf::Vector2f(250, 280), "Iluminada (descoberta, +R$ 10/h após 18h)", true),
                   Checkbox(sf::Vector2f(250, 302), "Premium (coberta + iluminada, +20%)", true)},
      qPoliticas_{Checkbox(sf::Vector2f(250, 348), "Flexível (100% até 1 dia antes)", true),
                  Checkbox(sf::Vector2f(250, 370), "Moderada (100% até 3 dias antes)", true),
                  Checkbox(sf::Vector2f(250, 392), "Rígida (50% até 7 dias antes)", true)},
      qModalidades_{Checkbox(sf::Vector2f(250, 438), "Futebol", false, 140),
                    Checkbox(sf::Vector2f(250, 460), "Basquete", false, 140),
                    Checkbox(sf::Vector2f(250, 482), "Vôlei", false, 140),
                    Checkbox(sf::Vector2f(250, 504), "Tênis", false, 140),
                    Checkbox(sf::Vector2f(400, 438), "Beach tennis", false, 140),
                    Checkbox(sf::Vector2f(400, 460), "Padel", false, 140),
                    Checkbox(sf::Vector2f(400, 482), "Handebol", false, 140),
                    Checkbox(sf::Vector2f(400, 504), "Atletismo", false, 140),
                    Checkbox(sf::Vector2f(550, 438), "Natação", false, 130),
                    Checkbox(sf::Vector2f(550, 460), "Futsal", false, 130),
                    Checkbox(sf::Vector2f(550, 482), "Futebol society", false, 130)},
      qEstrategias_{Checkbox(sf::Vector2f(690, 245), "Padrão (sem ajuste)", true, 250),
                    Checkbox(sf::Vector2f(690, 273), "Mensalista (-15%)", false, 250),
                    Checkbox(sf::Vector2f(690, 301), "Pico (+20%, 18h-22h)", false, 250)},
      qBotao_({250, 558, 300, 38}, "Cadastrar espaço"),
      qAlternar_({230, 338, 190, 38}, "Inativar espaço", cor::selecao, cor::destaqueHover),
      qAplicar_({690, 340, 390, 38}, "Aplicar estratégia", cor::selecao, cor::destaqueHover),
      qRenomear_({485, 184, 160, 36}, "Salvar nome", cor::destaque, cor::destaqueHover),
      qAtualizarPreco_({425, 280, 190, 36}, "Salvar novo preço", cor::destaque, cor::destaqueHover),
      qExcluir_({445, 338, 190, 38}, "Excluir espaço", cor::perigo, cor::perigoHover),
      qLista_({230, 112, 850, 455}, "Nenhum espaço esportivo cadastrado."),
      vitrineAcao_({820, 590, 260, 44}, "Reservar espaço", cor::destaque, cor::destaqueHover),
      configVoltar_({900, 24, 180, 38}, "Voltar à vitrine", cor::painel, cor::borda),

      // Tela de nova reserva
      rClientes_({230, 110, 410, 200}, "Cadastre um cliente primeiro."),
      rQuadras_({230, 135, 850, 190}, "Nenhum espaço disponível nesta modalidade."),
      rData_({230, 310, 170, 38}, "DD/MM/AAAA", TextField::Filtro::Data, 10),
      rHora_({420, 310, 120, 38}, "0 a 23", TextField::Filtro::Inteiro, 2),
      rDuracao_({560, 310, 120, 38}, "horas", TextField::Filtro::Inteiro, 2),
      rBotao_({230, 360, 220, 46}, "Criar reserva"),
      rVoltarModalidades_({900, 24, 180, 38}, "Voltar aos espaços", cor::painel, cor::borda),

      // Tela de reservas
      vLista_({230, 80, 850, 470}, "Nenhuma reserva ainda."),
      vConcluir_({230, 565, 200, 42}, "Concluir reserva"),
      vFalta_({445, 565, 200, 42}, "Registrar falta", cor::aviso, cor::avisoHover),
      vCancelar_({660, 565, 200, 42}, "Cancelar reserva", cor::perigo, cor::perigoHover),

      // Tela de avaliações
      aReservas_({230, 110, 410, 170}, "Selecione um espaço para avaliar."),
      aLista_({230, 110, 850, 470}, "Nenhuma avaliação recebida ainda."),
      aQuadras_({230, 110, 410, 170}, "Nenhum espaço esportivo cadastrado."),
      aNota_({230, 325, 110, 38}, "nota 1-5", TextField::Filtro::Inteiro, 1),
      aComentario_({355, 325, 400, 38}, "Comentário (opcional)", TextField::Filtro::Livre, 80),
      aBotao_({775, 325, 305, 38}, "Enviar avaliação"),

      // Tela de manutenção
      mQuadras_({230, 110, 410, 200}, "Selecione um espaço na lista acima."),
      mLista_({230, 465, 850, 62}, "Nenhuma manutenção registrada."),
      mInicio_({230, 555, 145, 34}, "DD/MM/AAAA", TextField::Filtro::Data, 10),
      mFim_({390, 555, 145, 34}, "DD/MM/AAAA", TextField::Filtro::Data, 10),
      mMotivo_({550, 555, 260, 34}, "Motivo da manutenção", TextField::Filtro::Livre, 60),
      mBotao_({825, 555, 125, 34}, "Agendar manutenção", cor::aviso, cor::avisoHover),
      mEncerrar_({960, 555, 120, 34}, "Encerrar selecionada", cor::selecao, cor::destaqueHover),

      msgOk_(true) {
    janela_.setFramerateLimit(60);
    qCategorias_[0].marcado = true;  // começa em "Simples"
    qPoliticas_[0].marcado = true;   // e política "Flexível"
    // Usa os mesmos cinco espacos padrao compartilhados com o modo headless.
    sistema_.cadastrarEspacosUFV();
    qEstrategias_[0].marcado = true;  // estratégia de preço "Padrão"
    dataCampo_.definir(dataIsoParaBr(sistema_.getDataAtual()));
    horaCampo_.definir(std::to_string(sistema_.getHoraAgora()));
    atualizarListas();
    carregarCamposQuadraSelecionada();
}

// ============================================================ ciclo principal ====

// Configura os atalhos laterais conforme o perfil escolhido.
void App::configurarPerfil(PerfilAcesso perfil) {
    perfil_ = perfil;
    modalidadeSelecionada_ = -1;
    clienteAtualId_ = -1;
    if (perfil_ == PerfilAcesso::Cliente) {
        menu_[0].setRotulo("Espaços esportivos");
        menu_[1].setRotulo("Minhas reservas");
        menu_[2].setRotulo("Minhas avaliações");
        menu_[3].setRotulo("Voltar ao início");
        tela_ = Tela::AcessoCliente;
        cNome_.limpar();
        cEmail_.limpar();
        cBotao_.setRotulo("Acessar sistema");
    } else if (perfil_ == PerfilAcesso::Gestor) {
        menu_[0].setRotulo("Espaços esportivos");
        menu_[1].setRotulo("Cadastrar espaço");
        menu_[2].setRotulo("Reservas");
        menu_[3].setRotulo("Avaliações");
        menu_[4].setRotulo("Clientes");
        menu_[5].setRotulo("Voltar ao início");
        tela_ = Tela::Quadras;
    } else {
        tela_ = Tela::Inicio;
    }
    atualizarListas();
}

// Retorna à seleção de perfil sem apagar os dados em memória do sistema.
void App::voltarInicio() {
    perfil_ = PerfilAcesso::Nenhum;
    tela_ = Tela::Inicio;
    clienteAtualId_ = -1;
    modalidadeSelecionada_ = -1;
    cNome_.limpar();
    cEmail_.limpar();
    for (int i = 0; i < 7; ++i) {
        menu_[i].setMarcado(false);
    }
    atualizarListas();
}

// Laço principal da janela: trata os eventos e redesenha a cada quadro. Erros do sistema
// lançados durante um evento viram mensagem na barra de status, sem derrubar o programa.
void App::executar() {
    while (janela_.isOpen()) {
        while (auto evento = janela_.pollEvent()) {
            if (evento->is<sf::Event::Closed>()) {
                janela_.close();
            } else {
                try {
                    tratarEvento(*evento);
                } catch (const ErroSistema& erro) {
                    mensagem(erro.what(), false);
                } catch (const std::exception& erro) {
                    mensagem(std::string("Erro inesperado: ") + erro.what(), false);
                } catch (...) {
                    mensagem("Erro inesperado de origem desconhecida ao processar a interface.", false);
                }
            }
        }
        desenhar();
    }
}

// Preenche "campos" com os campos de texto da tela atual, na ordem do Tab, e devolve quantos são.
// Devolve 0 nas telas sem campos.
int App::camposDaTela(TextField* campos[]) {
    if (tela_ == Tela::AcessoCliente) {
        campos[0] = &cNome_;
        campos[1] = &cEmail_;
        return 2;
    }
    if (tela_ == Tela::NovaQuadra) {
        campos[0] = &qNome_;
        campos[1] = &qPreco_;
        campos[2] = &qLocal_;
        return 3;
    }
    if (tela_ == Tela::ConfigurarQuadra && perfil_ == PerfilAcesso::Gestor) {
        campos[0] = &qEdNome_;
        campos[1] = &qEdPreco_;
        campos[2] = &mInicio_;
        campos[3] = &mFim_;
        campos[4] = &mMotivo_;
        return 5;
    }
    if (tela_ == Tela::ConfigurarQuadra) {
        campos[0] = &mInicio_;
        campos[1] = &mFim_;
        campos[2] = &mMotivo_;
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

// Marca só o botão de categoria escolhido (os demais ficam desmarcados). Idem para política e estratégia.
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

// Trata as telas de escolha de perfil e de identificação do cliente. Devolve true se o evento
// foi consumido aqui (não deve seguir para o restante da interface).
bool App::tratarTelaInicialOuAcesso(const sf::Event& e) {
    // A primeira escolha define apenas o fluxo: cliente se identifica; gestor administra.
    if (tela_ == Tela::Inicio) {
        if (inicioCliente_.clique(e)) {
            configurarPerfil(PerfilAcesso::Cliente);
        } else if (inicioGestor_.clique(e)) {
            configurarPerfil(PerfilAcesso::Gestor);
        }
        return true;
    }

    // A identificação do cliente acontece antes de liberar qualquer funcionalidade.
    if (tela_ == Tela::AcessoCliente) {
        cNome_.tratar(e);
        if (cEmail_.tratar(e)) acaoAcessarCliente();
        if (cBotao_.clique(e)) acaoAcessarCliente();
        if (cVoltar_.clique(e)) voltarInicio();
        return true;
    }
    return false;
}

// Trata o clique no menu lateral: troca de tela (tirando o foco dos campos da tela anterior) ou
// volta à tela inicial no último item. Devolve true se voltou ao início; senão false, para o
// evento seguir para a tela escolhida.
bool App::tratarMenu(const sf::Event& e, TextField* campos[]) {
    const int quantidadeMenu = perfil_ == PerfilAcesso::Cliente ? 4 : 6;
    for (int i = 0; i < quantidadeMenu; i++) {
        if (menu_[i].clique(e)) {
            const int qtd = camposDaTela(campos);
            for (int k = 0; k < qtd; k++) campos[k]->focar(false);
            if ((perfil_ == PerfilAcesso::Cliente && i == 3) ||
                (perfil_ == PerfilAcesso::Gestor && i == 5)) {
                voltarInicio();
                return true;
            }
            if (perfil_ == PerfilAcesso::Cliente) {
                const Tela destinos[3] = {Tela::Quadras, Tela::Reservas, Tela::Avaliacoes};
                if (i < 3) {
                    tela_ = destinos[i];
                    if (i == 0) {
                        modalidadeSelecionada_ = -1;
                        rQuadras_.limparSelecao();
                        atualizarListas();
                    }
                }
            } else if (perfil_ == PerfilAcesso::Gestor) {
                const Tela destinos[5] = {Tela::Quadras, Tela::NovaQuadra, Tela::Reservas,
                                          Tela::Avaliacoes, Tela::Clientes};
                if (i < 5) tela_ = destinos[i];
            }
        }
    }
    return false;
}

// Trata a vitrine de espaços: seleção de cartões e o botão de ação, que abre a configuração
// (gestor) ou a reserva (cliente, se o espaço estiver ativo e fora de manutenção).
// Devolve false se a tela atual não for a vitrine.
bool App::tratarTelaVitrine(const sf::Event& e) {
    if (tela_ != Tela::Quadras) return false;

    const int selecaoAnterior = qLista_.selecionadoId();
    qLista_.tratarCartoes(e);
    if (qLista_.selecionadoId() != selecaoAnterior) carregarCamposQuadraSelecionada();
    if (vitrineAcao_.clique(e)) {
        const Quadra* q = sistema_.buscarQuadra(qLista_.selecionadoId());
        if (q == nullptr) {
            mensagem("Selecione um espaço primeiro.", false);
        } else if (perfil_ == PerfilAcesso::Gestor) {
            tela_ = Tela::ConfigurarQuadra;
        } else if (!q->isAtiva() || sistema_.quadraEmManutencao(q->getId())) {
            mensagem("Este espaço está indisponível para reservas.", false);
        } else {
            rQuadras_.selecionarId(q->getId());
            modalidadeSelecionada_ = q->getQtdTipos() > 0 ? static_cast<int>(q->getTipo(0)) : -1;
            rData_.limpar(); rHora_.limpar(); rDuracao_.limpar();
            tela_ = Tela::NovaReserva;
        }
    }
    return false;
}

// Trata a tela de configuração de um espaço (só para o gestor): estratégia de preço, ativar ou
// desativar, renomear, preço, excluir e manutenções. Devolve false fora dessa tela.
bool App::tratarTelaConfiguracao(const sf::Event& e) {
    if (tela_ != Tela::ConfigurarQuadra || perfil_ != PerfilAcesso::Gestor) return false;
    if (configVoltar_.clique(e)) { tela_ = Tela::Quadras; return true; }
    mLista_.tratar(e);
    for (int i = 0; i < 3; i++)
        if (qEstrategias_[i].clique(e)) selecionarEstrategia(i);
    if (qAlternar_.clique(e)) acaoAlternarQuadra();
    if (qAplicar_.clique(e)) acaoAplicarEstrategia();
    qEdNome_.tratar(e);
    if (qRenomear_.clique(e)) acaoRenomearQuadra();
    qEdPreco_.tratar(e);
    if (qAtualizarPreco_.clique(e)) acaoAtualizarPreco();
    if (qExcluir_.clique(e)) {
        acaoExcluirQuadra();
        if (sistema_.buscarQuadra(qLista_.selecionadoId()) == nullptr) tela_ = Tela::Quadras;
    }
    mInicio_.tratar(e); mFim_.tratar(e); mMotivo_.tratar(e);
    if (mBotao_.clique(e)) acaoRegistrarManutencao();
    if (mEncerrar_.clique(e)) acaoEncerrarManutencao();
    return true;
}

// Botão "voltar" da tela de reserva do cliente, de volta à vitrine. Devolve true se foi clicado.
bool App::tratarVoltarModalidades(const sf::Event& e) {
    if (tela_ == Tela::NovaReserva && perfil_ == PerfilAcesso::Cliente &&
        rVoltarModalidades_.clique(e)) {
        tela_ = Tela::Quadras;
        return true;
    }
    return false;
}

// Navegação por teclado entre os campos de texto da tela (Tab e Shift+Tab).
void App::tratarNavegacaoPorTeclado(const sf::Event& e, TextField* campos[]) {
    // Tab passa para o próximo campo de texto.
    const auto* tecla = e.getIf<sf::Event::KeyPressed>();
    if (tecla != nullptr && tecla->code == sf::Keyboard::Key::Tab) {
        const int qtd = camposDaTela(campos);
        for (int i = 0; i < qtd; i++) {
            if (campos[i]->focado()) {
                campos[i]->focar(false);
                int proximo = (i + 1) % qtd;
                if (tecla->shift) proximo = (i + qtd - 1) % qtd;
                campos[proximo]->focar(true);
                break;
            }
        }
    }
}

// Repassa o evento aos componentes da tela atual (listas, campos e botões) e dispara as ações
// correspondentes. As ações exclusivas do gestor conferem o perfil antes de executar.
void App::tratarConteudoDaTela(const sf::Event& e) {
    if (tela_ == Tela::Clientes) {
        // A área de clientes é somente consulta para o gestor.
        cLista_.tratar(e);
        if (perfil_ == PerfilAcesso::Gestor && cDesbloquear_.clique(e)) {
            acaoDesbloquearCliente();
        }
    } else if (tela_ == Tela::NovaQuadra && perfil_ == PerfilAcesso::Gestor) {
        qNome_.tratar(e);
        qPreco_.tratar(e);
        if (qLocal_.tratar(e)) acaoCadastrarQuadra();
        for (int i = 0; i < 4; i++)
            if (qCategorias_[i].clique(e)) selecionarCategoria(i);
        for (int i = 0; i < 3; i++)
            if (qPoliticas_[i].clique(e)) selecionarPolitica(i);
        for (int i = 0; i < 11; i++)
            if (qModalidades_[i].clique(e)) qModalidades_[i].marcado = !qModalidades_[i].marcado;
        if (qBotao_.clique(e)) acaoCadastrarQuadra();
    } else if (tela_ == Tela::NovaReserva && perfil_ == PerfilAcesso::Cliente) {
        rData_.tratar(e);
        rHora_.tratar(e);
        if (rDuracao_.tratar(e)) acaoCriarReserva();
        if (rBotao_.clique(e)) acaoCriarReserva();
    } else if (tela_ == Tela::Reservas) {
        vLista_.tratar(e);
        if (perfil_ == PerfilAcesso::Gestor && vConcluir_.clique(e)) acaoConcluirReserva();
        if (perfil_ == PerfilAcesso::Gestor && vFalta_.clique(e)) acaoRegistrarFalta();
        if (vCancelar_.clique(e)) acaoCancelarReserva();
    } else if (tela_ == Tela::Avaliacoes) {
        aLista_.tratar(e);
        aQuadras_.tratar(e);
        if (perfil_ == PerfilAcesso::Cliente) {
            aNota_.tratar(e);
            if (aComentario_.tratar(e)) acaoAvaliar();
            if (aBotao_.clique(e)) acaoAvaliar();
        }
    } else if (tela_ == Tela::Manutencao) {
        mQuadras_.tratar(e);
        mLista_.tratar(e);
        mInicio_.tratar(e);
        mFim_.tratar(e);
        if (mMotivo_.tratar(e)) acaoRegistrarManutencao();
        if (mBotao_.clique(e)) acaoRegistrarManutencao();
        if (mEncerrar_.clique(e)) acaoEncerrarManutencao();
    }
}

// Aplica ao sistema a data e a hora digitadas pelo gestor.
// Valores inválidos ou iguais aos atuais são ignorados.
void App::sincronizarRelogioSimulado() {
    if (perfil_ != PerfilAcesso::Gestor) return;

    const std::string dataComputador = Relogio::dataAtualDoComputador();
    const std::string textoData = dataCampo_.valor();
    const std::string dataAtual = dataBrParaIso(textoData);
    if (textoData.empty() && !dataCampo_.focado()) {
        dataCampo_.definir(dataIsoParaBr(dataComputador));
        mensagem("A data não pode ficar vazia. O campo foi redefinido para a data do computador.",
                 false);
    } else if (textoData.size() == 10 && !SistemaGestao::dataValida(dataAtual)) {
        dataCampo_.definir(dataIsoParaBr(dataComputador));
        dataCampo_.focar(false);
        mensagem("Data inválida. O campo foi redefinido para a data do computador.", false);
    } else if (SistemaGestao::dataValida(dataAtual) &&
               dataAtual != sistema_.getDataAtual()) {
        if (dataAtual < sistema_.getDataAtual()) {
            if (dataAtual != dataComputador) {
                dataCampo_.definir(dataIsoParaBr(dataComputador));
                dataCampo_.focar(false);
                mensagem("Não é possível alterar a data para antes da data atual.", false);
            }
        } else if (sistema_.definirDataAtual(dataAtual)) {
            atualizarListas();
        } else {
            dataCampo_.definir(dataIsoParaBr(dataComputador));
            dataCampo_.focar(false);
            mensagem(sistema_.getUltimoErro(), false);
        }
    }

    if (horaCampo_.valor().empty() && !horaCampo_.focado()) {
        horaCampo_.definir(std::to_string(sistema_.getHoraAgora()));
        mensagem("A hora não pode ficar vazia. O campo foi redefinido para o horário atual.", false);
    }

    // O mesmo vale para a hora de agora (0 a 23).
    int hora = 0;
    if (lerInteiro(horaCampo_.valor(), hora) &&
        hora <= 23 && hora != sistema_.getHoraAgora()) {
        sistema_.definirHoraAgora(hora);
    }
}

// Campos globais do gestor são tratados antes dos eventos específicos de cada tela.
void App::tratarEvento(const sf::Event& e) {
    TextField* campos[6] = {};
    if (perfil_ == PerfilAcesso::Gestor) {
        if (dataCampo_.tratar(e) && dataCampo_.valor().empty()) {
            dataCampo_.focar(false);
        }
        if (horaCampo_.tratar(e) && horaCampo_.valor().empty()) {
            horaCampo_.focar(false);
        }
        if (const auto* tecla = e.getIf<sf::Event::KeyPressed>();
            tecla != nullptr && tecla->code == sf::Keyboard::Key::Tab) {
            if (dataCampo_.focado()) dataCampo_.focar(false);
            if (horaCampo_.focado()) horaCampo_.focar(false);
        }
        sincronizarRelogioSimulado();
    }
    if (tratarTelaInicialOuAcesso(e)) return;
    if (tratarMenu(e, campos)) return;
    if (tratarTelaVitrine(e)) return;
    if (tratarTelaConfiguracao(e)) return;
    if (tratarVoltarModalidades(e)) return;

    tratarNavegacaoPorTeclado(e, campos);
    tratarConteudoDaTela(e);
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
    }
    cLista_.terminar();
    rClientes_.terminar();

    // ----- Quadras: vitrine compartilhada pelos perfis e lista filtrada para reservas.
    qLista_.comecar();
    rQuadras_.comecar();
    mQuadras_.comecar();
    aQuadras_.comecar();
    for (int i = 0; i < sistema_.getQtdQuadras(); i++) {
        const Quadra* q = sistema_.getQuadra(i);
        std::string situacao = !q->isAtiva() ? "Inativa" :
            (sistema_.quadraEmManutencao(q->getId()) ? "Em manutenção" : "Disponível");
        std::string modalidades = q->tiposComoTexto();
        std::string cartao = q->getNome() + "\n" + modalidades + "  |  " + q->getLocalizacao() +
            "\nCategoria: " + q->getCategoria() +
            "\nCancelamento: " + politicaDaQuadra(*q) +
            "\n" + dinheiro(q->getPrecoHora()) + "/hora  |  " +
            notaDaQuadra(sistema_, q->getId()) + "  |  " + situacao;
        std::string curta = "#" + std::to_string(q->getId()) + "  " + q->getNome() +
            "  |  " + dinheiro(q->getPrecoHora()) + "/h";
        std::string avaliacao = "#" + std::to_string(q->getId()) + "  " + q->getNome() +
            "  |  " + notaDaQuadra(sistema_, q->getId()) +
            "  |  reclamações: " + std::to_string(q->getReclamacoes());
        qLista_.adicionar(cartao, q->getId());
        if (q->isAtiva() && !sistema_.quadraEmManutencao(q->getId())) {
            rQuadras_.adicionar(curta, q->getId());
        }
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
        std::string quando = "#" + std::to_string(r->getId()) + "   " + dataIsoParaBr(r->getDataReserva()) + "   " +
                             horaTexto(r->getHorarioInicio()) + "-" +
                             horaTexto(r->getHorarioFim());

        std::string linha = quando + "  |  " + r->getNomeQuadra() + "  |  " + nomeCliente +
                            "  |  " + dinheiro(r->getValorTotal());
        if (r->getDesconto() > 0) {
            linha += " (cupom " + std::to_string(r->getDesconto()) + "%)";
        }
        linha += "  |  " + r->getStatusTexto();
        if (r->getStatus() == StatusReserva::Cancelada && r->getReembolso() > 0) {
            linha += r->temReembolsoPendente()
                ? " (reembolso pendente " + dinheiro(r->getReembolso()) + ")"
                : " (reembolso " + dinheiro(r->getReembolso()) + ")";
        }
        if (perfil_ != PerfilAcesso::Cliente ||
            (clienteAtualId_ != -1 && c != nullptr && c->getId() == clienteAtualId_)) {
            vLista_.adicionar(linha, r->getId());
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
        std::string origem = a->getReservaId() > 0
                                 ? "reserva #" + std::to_string(a->getReservaId())
                                 : "avaliação direta";
        std::string linha = origem + "  |  nota " + std::to_string(a->getNota()) +
                            "  |  " + q->getNome();
        if (!a->getComentario().empty()) {
            linha += "  |  " + a->getComentario();
        }
        linha += "  |  " + c->getNome();
        if (perfil_ != PerfilAcesso::Cliente || a->getClienteId() == clienteAtualId_) {
            aLista_.adicionar(linha, a->getId());
        }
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
                              dataIsoParaBr(m->getDataInicio()) + " a " + dataIsoParaBr(m->getDataFim()) + "  |  " +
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
            cReservas_.adicionar("#" + std::to_string(r->getId()) + "  " + dataIsoParaBr(r->getDataReserva()) +
                                     "  " + horaTexto(r->getHorarioInicio()) + "  |  " +
                                     r->getStatusTexto() + "  |  " + r->getNomeQuadra(),
                                 r->getId());
        }
    }
    cReservas_.terminar();
}
