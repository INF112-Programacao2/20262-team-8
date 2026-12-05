#include "gui/app.hpp"

#include <string>

using namespace ui;

namespace {

const unsigned LARGURA_JANELA = 1100;
const unsigned ALTURA_JANELA = 680;
const float LARGURA_LATERAL = 210.f;

std::string dinheiro(double valor) {
    long centavosTotal = static_cast<long>(valor * 100 + 0.5);
    long reais = centavosTotal / 100;
    long centavos = centavosTotal % 100;
    std::string resultado = "R$ " + std::to_string(reais) + ",";
    if (centavos < 10) resultado += "0";
    resultado += std::to_string(centavos);
    return resultado;
}


std::string decimalTexto(double valor) {
    int decimos = static_cast<int>(valor * 10 + 0.5);
    return std::to_string(decimos / 10) + "," + std::to_string(decimos % 10);
}

std::string notaDaQuadra(const SistemaGestao& sistema, int quadraId) {
    int quantidade = sistema.contarAvaliacoesDaQuadra(quadraId);
    if (quantidade == 0) return "sem avaliações";
    return "nota " + decimalTexto(sistema.mediaDaQuadra(quadraId)) + " (" +
           std::to_string(quantidade) + ")";
}

std::string politicaDaQuadra(const Quadra& quadra) {
    const PoliticaCancelamento* politica = quadra.getPolitica();
    if (politica == nullptr) return "Não definida";
    return politica->getNome() + " (" + politica->getDescricao() + ")";
}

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

std::string primeiraLinha(const std::string& textoCompleto, float larguraMax,
                          std::string& resto) {
    resto.clear();
    if (largura(sfStr(textoCompleto), 16) <= larguraMax) return textoCompleto;

    int corte = -1;
    for (int i = 0; i < static_cast<int>(textoCompleto.size()); ++i) {
        if (textoCompleto[i] == ' ') {
            if (largura(sfStr(textoCompleto.substr(0, i)), 16) <= larguraMax) corte = i;
            else break;
        }
    }
    if (corte == -1) return textoCompleto;
    resto = textoCompleto.substr(corte + 1);
    return textoCompleto.substr(0, corte);
}

}  // namespace

// ================================================================== desenho ====
void App::desenhar() {
    janela_.clear(cor::fundo);
    if (tela_ == Tela::Inicio) {
        desenharInicio();
        desenharStatus();
        janela_.display();
        return;
    }
    if (tela_ == Tela::AcessoCliente) {
        desenharAcessoCliente();
        desenharStatus();
        janela_.display();
        return;
    }
    desenharLateral();
    if (tela_ == Tela::Modalidades) {
        desenharModalidades();
    } else if (tela_ == Tela::Clientes) {
        desenharClientes();
    } else if (tela_ == Tela::Quadras) {
        desenharQuadras();
    } else if (tela_ == Tela::ConfigurarQuadra) {
        desenharConfigurarQuadra();
    } else if (tela_ == Tela::NovaQuadra) {
        desenharNovaQuadra();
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

void App::desenharInicio() {
    // Tela inicial inspirada no cartão de seleção de perfil enviado como referência.
    const std::string titulo = "Reservas de Espaços Esportivos";
    const std::string subtitulo = "Escolha como deseja acessar.";
    texto(janela_, titulo, 32,
          (LARGURA_JANELA - largura(sfStr(titulo), 32)) / 2.f, 112, cor::texto, true);
    texto(janela_, subtitulo, 17,
          (LARGURA_JANELA - largura(sfStr(subtitulo), 17)) / 2.f, 164, cor::textoFraco);

    inicioCliente_.desenhar(janela_);
    inicioGestor_.desenhar(janela_);

    // Ícone simples de usuário, desenhado com primitivas nativas da SFML.
    sf::CircleShape cabeca(8.f);
    cabeca.setPosition({207.f, 274.f});
    cabeca.setFillColor(sf::Color::Transparent);
    cabeca.setOutlineColor(cor::destaqueHover);
    cabeca.setOutlineThickness(2.f);
    janela_.draw(cabeca);
    sf::CircleShape corpo(15.f, 30);
    corpo.setPosition({200.f, 292.f});
    corpo.setScale({1.f, 0.62f});
    corpo.setFillColor(sf::Color::Transparent);
    corpo.setOutlineColor(cor::destaqueHover);
    corpo.setOutlineThickness(2.f);
    janela_.draw(corpo);

    texto(janela_, "Sou cliente", 19, 250, 263, cor::texto, true);
    texto(janela_, "Cadastro individual, reservas e avaliações próprias.",
          14, 250, 298, cor::textoFraco);

    // Ícone de escudo para representar a área administrativa.
    sf::ConvexShape escudo;
    escudo.setPointCount(6);
    escudo.setPoint(0, {218.f, 382.f});
    escudo.setPoint(1, {232.f, 387.f});
    escudo.setPoint(2, {230.f, 410.f});
    escudo.setPoint(3, {218.f, 420.f});
    escudo.setPoint(4, {206.f, 410.f});
    escudo.setPoint(5, {204.f, 387.f});
    escudo.setFillColor(sf::Color::Transparent);
    escudo.setOutlineColor(cor::destaqueHover);
    escudo.setOutlineThickness(2.f);
    janela_.draw(escudo);
    texto(janela_, "Sou gestor", 19, 250, 383, cor::texto, true);
    texto(janela_, "Acesso administrativo para gerenciar espaços esportivos e reservas.",
          14, 250, 418, cor::textoFraco);
}

void App::desenharAcessoCliente() {
    // Formulário centralizado e mais abaixo, com espaço entre os campos.
    const std::string identificacao = "IDENTIFICAÇÃO DO CLIENTE";
    const std::string titulo = "Encontre seu próximo espaço esportivo";
    const std::string subtitulo = "Informe seu nome e um contato para associar suas reservas.";
    texto(janela_, identificacao, 14,
          (LARGURA_JANELA - largura(sfStr(identificacao), 14)) / 2.f, 118,
          cor::destaqueHover, true);
    texto(janela_, titulo, 25,
          (LARGURA_JANELA - largura(sfStr(titulo), 25)) / 2.f, 148, cor::texto, true);
    texto(janela_, subtitulo, 14,
          (LARGURA_JANELA - largura(sfStr(subtitulo), 14)) / 2.f, 190, cor::textoFraco);

    retangulo(janela_, {320, 235, 460, 365}, cor::painel, cor::borda, 1);
    texto(janela_, "Nome completo", 14, 350, 263, cor::textoFraco);
    cNome_.desenhar(janela_, relogio_);
    texto(janela_, "E-mail ou telefone", 14, 350, 363, cor::textoFraco);
    cEmail_.desenhar(janela_, relogio_);
    cBotao_.desenhar(janela_);
    cVoltar_.desenhar(janela_);
    const std::string dica = "Já tem cadastro? Use o mesmo nome e contato.";
    texto(janela_, dica, 13,
          (LARGURA_JANELA - largura(sfStr(dica), 13)) / 2.f, 620, cor::textoFraco);
}

void App::desenharModalidades() {
    texto(janela_, "Nova reserva", 26, 230, 24, cor::texto, true);
    texto(janela_, "Escolha sua modalidade", 31, 230, 66, cor::texto, true);
    texto(janela_, "Encontre espaços preparados para a modalidade que você deseja praticar.",
          15, 232, 108, cor::textoFraco);
    const char* titulos[6] = {"Futebol Society", "Tênis", "Beach Tennis", "Basquete",
                              "Vôlei", "Handebol"};
    const char* descricoes[6] = {"Gramado e estrutura completa.", "Saibro e quadras rápidas.",
                                 "Areia tratada para partidas em dupla.", "Quadras oficiais e street.",
                                 "Jogos e partidas em equipe.", "Espaço para treinos e partidas."};
    const char iniciais[6] = {'F', 'T', 'B', 'B', 'V', 'H'};
    const float xs[6] = {230, 510, 790, 230, 510, 790};
    const float ys[6] = {125, 125, 125, 280, 280, 280};
    for (int i = 0; i < 6; ++i) {
        modalidadeBotoes_[i].desenhar(janela_);
        retangulo(janela_, {xs[i] + 16, ys[i] + 18, 38, 38}, cor::campo, cor::borda, 1);
        texto(janela_, std::string(1, iniciais[i]), 20, xs[i] + 28, ys[i] + 23,
              cor::destaque, true);
        texto(janela_, titulos[i], 17, xs[i] + 16, ys[i] + 66, cor::texto, true);
        texto(janela_, descricoes[i], 12, xs[i] + 16, ys[i] + 98, cor::textoFraco);
    }
}

void App::desenharLateral() {
    retangulo(janela_, {0, 0, LARGURA_LATERAL, float(ALTURA_JANELA)}, cor::lateral);
    texto(janela_, "Reservas", 26, 20, 24, cor::texto, true);
    texto(janela_, "Esportivos", 16, 22, 62, cor::textoFraco);
    texto(janela_, perfil_ == PerfilAcesso::Cliente ? "PERFIL CLIENTE" : "PERFIL GESTOR",
          12, 20, 88, cor::ok, true);

    int indiceAtivo = -1;
    if (perfil_ == PerfilAcesso::Cliente) {
        if (tela_ == Tela::Modalidades || tela_ == Tela::Quadras || tela_ == Tela::NovaReserva) indiceAtivo = 0;
        else if (tela_ == Tela::Reservas) indiceAtivo = 1;
        else if (tela_ == Tela::Avaliacoes) indiceAtivo = 2;
    } else {
        if (tela_ == Tela::Quadras || tela_ == Tela::ConfigurarQuadra) indiceAtivo = 0;
        else if (tela_ == Tela::NovaQuadra) indiceAtivo = 1;
        else if (tela_ == Tela::Reservas) indiceAtivo = 2;
        else if (tela_ == Tela::Avaliacoes) indiceAtivo = 3;
        else if (tela_ == Tela::Clientes) indiceAtivo = 4;
    }
    const int quantidadeMenu = perfil_ == PerfilAcesso::Cliente ? 4 : 6;
    for (int i = 0; i < quantidadeMenu; i++) {
        menu_[i].setMarcado(i == indiceAtivo);
        menu_[i].desenhar(janela_);
    }

    if (perfil_ == PerfilAcesso::Gestor) {
        texto(janela_, "Data de hoje", 14, 17, 442, cor::textoFraco);
        hojeCampo_.desenhar(janela_, relogio_);
        texto(janela_, "Hora de agora (0 a 23)", 14, 17, 506, cor::textoFraco);
        horaCampo_.desenhar(janela_, relogio_);
    }

    texto(janela_, "Clientes: " + std::to_string(sistema_.getQtdClientes()), 14, 20, 574,
          cor::textoFraco);
    texto(janela_, "Espaços: " + std::to_string(sistema_.getQtdQuadras()), 14, 20, 598,
          cor::textoFraco);
    texto(janela_, "Reservas ativas: " + std::to_string(sistema_.contarReservasAtivas()), 14, 20,
          630, cor::textoFraco);
}

void App::desenharClientes() {
    texto(janela_, "Clientes cadastrados", 26, 230, 24, cor::texto, true);
    texto(janela_, "Consulte os clientes que se identificaram no sistema.",
          15, 230, 62, cor::textoFraco);
    cLista_.desenhar(janela_);
    if (perfil_ == PerfilAcesso::Gestor) {
        cDesbloquear_.desenhar(janela_);
        texto(janela_, "O cadastro é feito pelo próprio cliente ao acessar o sistema.",
              14, 580, 578, cor::textoFraco);
    }
}

void App::desenharConfigurarQuadra() {
    texto(janela_, "Configurar espaço", 26, 230, 20, cor::texto, true);
    configVoltar_.desenhar(janela_);
    const Quadra* q = sistema_.buscarQuadra(qLista_.selecionadoId());
    if (q == nullptr) {
        texto(janela_, "Nenhum espaço selecionado.", 16, 230, 85, cor::textoFraco);
        return;
    }
    const std::string situacao = !q->isAtiva() ? "INATIVA" :
        (sistema_.quadraEmManutencao(q->getId()) ? "EM MANUTENÇÃO" : "DISPONÍVEL");
    retangulo(janela_, {230, 72, 850, 78}, cor::painel, cor::borda, 1);
    texto(janela_, q->getNome() + "  |  " + nomeTipoQuadra(q->getTipo(0)) +
          "  |  " + dinheiro(q->getPrecoHora()) + "/hora  |  " + situacao,
          16, 248, 82, cor::texto, true);
    texto(janela_, q->getLocalizacao() + "  |  " + notaDaQuadra(sistema_, q->getId()),
          13, 248, 108, cor::textoFraco);
    texto(janela_, "Categoria: " + q->getCategoria() + "  |  Política de cancelamento: " +
          politicaDaQuadra(*q), 13, 248, 130, cor::textoFraco);

    texto(janela_, "PREÇO DO ESPAÇO", 13, 230, 160, cor::texto, true);
    texto(janela_, "Novo preço por hora (R$)", 12, 230, 184, cor::textoFraco);
    qEdPreco_.desenhar(janela_, relogio_);
    qAtualizarPreco_.desenhar(janela_);

    texto(janela_, "SITUAÇÃO", 13, 230, 275, cor::texto, true);
    qAlternar_.desenhar(janela_);
    qExcluir_.desenhar(janela_);

    texto(janela_, "ESTRATÉGIA DE PREÇO", 13, 690, 205, cor::texto, true);
    for (int i = 0; i < 3; ++i) qEstrategias_[i].desenhar(janela_);
    qAplicar_.desenhar(janela_);

    texto(janela_, "MANUTENÇÃO", 13, 230, 420, cor::texto, true);
    mLista_.desenhar(janela_);
    texto(janela_, "Início", 11, 230, 535, cor::textoFraco);
    texto(janela_, "Fim", 11, 390, 535, cor::textoFraco);
    texto(janela_, "Motivo", 11, 550, 535, cor::textoFraco);
    mInicio_.desenhar(janela_, relogio_);
    mFim_.desenhar(janela_, relogio_);
    mMotivo_.desenhar(janela_, relogio_);
    mBotao_.desenhar(janela_);
    mEncerrar_.desenhar(janela_);
}

void App::desenharQuadras() {
    texto(janela_, "Encontre seu espaço esportivo", 27, 230, 22, cor::texto, true);
    texto(janela_, perfil_ == PerfilAcesso::Cliente
          ? "Escolha um espaço para jogar e faça sua reserva."
          : "Todos os espaços cadastrados. Selecione um para configurar.",
          15, 230, 60, cor::textoFraco);
    qLista_.desenharCartoes(janela_);
    const Quadra* q = sistema_.buscarQuadra(qLista_.selecionadoId());
    if (q != nullptr) {
        const bool reservavel = q->isAtiva() && !sistema_.quadraEmManutencao(q->getId());
        vitrineAcao_.setRotulo(perfil_ == PerfilAcesso::Gestor ? "Configurar espaço" :
                               (reservavel ? "Reservar espaço" : "Indisponível"));
        vitrineAcao_.desenhar(janela_);
    } else {
        texto(janela_, "Selecione um cartão para continuar.", 14, 230, 590, cor::textoFraco);
    }
}

void App::desenharNovaQuadra() {
    texto(janela_, "Cadastrar novo espaço esportivo", 26, 230, 24, cor::texto, true);
    texto(janela_, "Preencha os dados do espaço e escolha as modalidades atendidas.",
          14, 230, 58, cor::textoFraco);
    retangulo(janela_, {230, 88, 850, 520}, cor::painel, cor::borda, 1);
    texto(janela_, "Nome do espaço", 14, 250, 104, cor::textoFraco);
    qNome_.desenhar(janela_, relogio_);
    texto(janela_, "Preço por hora (R$)", 14, 250, 160, cor::textoFraco);
    texto(janela_, "Localização", 14, 410, 160, cor::textoFraco);
    qPreco_.desenhar(janela_, relogio_);
    qLocal_.desenhar(janela_, relogio_);

    texto(janela_, "Categoria", 14, 250, 216, cor::textoFraco);
    for (int i = 0; i < 4; i++) qCategorias_[i].desenhar(janela_);
    texto(janela_, "Política de cancelamento", 14, 250, 328, cor::textoFraco);
    for (int i = 0; i < 3; i++) qPoliticas_[i].desenhar(janela_);
    texto(janela_, "Modalidades atendidas (selecione ao menos uma)",
          14, 250, 418, cor::textoFraco);
    for (int i = 0; i < 11; i++) {
        qModalidades_[i].desenhar(janela_);
    }
    qBotao_.desenhar(janela_);
}

void App::desenharNovaReserva() {
    texto(janela_, "Nova reserva", 26, 230, 24, cor::texto, true);
    rVoltarModalidades_.desenhar(janela_);
    const Cliente* clienteLogado = sistema_.buscarCliente(clienteAtualId_);
    const std::string nomeCliente = clienteLogado ? clienteLogado->getNome() : "Cliente não identificado";
    const Quadra* quadra = sistema_.buscarQuadra(rQuadras_.selecionadoId());
    texto(janela_, "Cliente: " + nomeCliente, 15, 230, 70, cor::destaque, true);

    if (quadra == nullptr) {
        texto(janela_, "Nenhum espaço selecionado. Volte à vitrine e escolha um espaço.",
              15, 230, 120, cor::erro);
        return;
    }
    retangulo(janela_, {230, 112, 850, 88}, cor::painel, cor::borda, 1);
    std::string modalidades;

    for (int i = 0; i < quadra->getQtdTipos(); i++) {
    if (i > 0) {
        modalidades += ", ";
    }

    modalidades += nomeTipoQuadra(quadra->getTipo(i));
    }

    texto(janela_, quadra->getNome() + "  |  " + modalidades,
      17, 248, 125, cor::texto, true);
    texto(janela_, quadra->getLocalizacao() + "  |  " + dinheiro(quadra->getPrecoHora()) + "/hora",
          14, 248, 158, cor::textoFraco);
    texto(janela_, "Categoria: " + quadra->getCategoria() + "  |  Cancelamento: " +
          politicaDaQuadra(*quadra), 13, 248, 180, cor::textoFraco);

    texto(janela_, "Escolha data, horário e duração", 18, 230, 238, cor::texto, true);
    texto(janela_, "Data (DD/MM/AAAA)", 14, 230, 278, cor::textoFraco);
    texto(janela_, "Início (hora)", 14, 430, 278, cor::textoFraco);
    texto(janela_, "Duração (h)", 14, 570, 278, cor::textoFraco);
    rData_.desenhar(janela_, relogio_);
    rHora_.desenhar(janela_, relogio_);
    rDuracao_.desenhar(janela_, relogio_);

    std::string estimado = "Valor estimado: -";
    std::string cupom = "";
    const Cliente* cliente = sistema_.buscarCliente(clienteAtualId_);
    int inicio = 0;
    int duracao = 1;
    bool inicioOk = lerInteiro(rHora_.valor(), inicio);
    if (!rDuracao_.valor().empty()) lerInteiro(rDuracao_.valor(), duracao);
    if (inicioOk && inicio <= 23 && duracao >= 1 && inicio + duracao <= 24) {
        double valor = quadra->calcularValorReserva(duracao, inicio);
        if (cliente != nullptr && cliente->getDescontoProximaReserva() > 0) {
            int desconto = cliente->getDescontoProximaReserva();
            valor = valor * (100 - desconto) / 100.0;
            cupom = "Cupom de " + std::to_string(desconto) + "% será aplicado.";
        }
        estimado = "Valor estimado: " + dinheiro(valor);
    }
    texto(janela_, estimado, 21, 730, 300, cor::ok, true);
    texto(janela_, cupom, 14, 730, 333, cor::ok);
    rBotao_.desenhar(janela_);
    texto(janela_, "A reserva será confirmada somente se o espaço estiver disponível no período.",
          14, 230, 500, cor::textoFraco);
}

void App::desenharReservas() {
    texto(janela_, perfil_ == PerfilAcesso::Cliente ? "Minhas reservas" : "Reservas recebidas",
          26, 230, 24, cor::texto, true);
    if (perfil_ == PerfilAcesso::Cliente && clienteAtualId_ == -1) {
        texto(janela_, "Selecione seu cadastro na opção 'Meu cadastro' para consultar suas reservas.",
              14, 230, 57, cor::textoFraco);
    } else if (perfil_ == PerfilAcesso::Gestor) {
    texto(janela_,
          "Concluir e Registrar falta só valem para reservas que já começaram (veja a data e a hora na lateral).",
          13, 230, 57, cor::textoFraco);
    }
    vLista_.desenhar(janela_);
    if (perfil_ == PerfilAcesso::Gestor) {
        vConcluir_.desenhar(janela_);
        vFalta_.desenhar(janela_);
    }
    vCancelar_.desenhar(janela_);
}

void App::desenharAvaliacoes() {
    texto(janela_, "Avaliações", 26, 230, 24, cor::texto, true);

    if (perfil_ == PerfilAcesso::Cliente) {
        texto(janela_, "Escolha o espaço que deseja avaliar", 15, 230, 82, cor::textoFraco);
        aQuadras_.desenhar(janela_);
        texto(janela_, "Dê uma nota de 1 a 5 e, se quiser, escreva um comentário",
              15, 230, 295, cor::textoFraco);
        aNota_.desenhar(janela_, relogio_);
        aComentario_.desenhar(janela_, relogio_);
        aBotao_.desenhar(janela_);
        texto(janela_, "Você pode avaliar cada espaço uma vez.",
              13, 230, 385, cor::textoFraco);
        texto(janela_,
              "Notas 1 ou 2 registram uma reclamação e podem gerar um cupom de compensação.",
              13, 230, 407, cor::textoFraco);
    } else {
        texto(janela_, "Avaliações recebidas", 15, 230, 82, cor::textoFraco);
        aLista_.desenhar(janela_);
    }
}

void App::desenharManutencao() {
    texto(janela_, "Manutenção de espaços esportivos", 26, 230, 24, cor::texto, true);
    texto(janela_, "1. Escolha o espaço", 15, 230, 82, cor::textoFraco);
    texto(janela_, "Manutenções registradas", 15, 660, 82, cor::textoFraco);
    mQuadras_.desenhar(janela_);
    mLista_.desenhar(janela_);

    texto(janela_, "2. Período e motivo", 15, 230, 322, cor::textoFraco);
    mInicio_.desenhar(janela_, relogio_);
    mFim_.desenhar(janela_, relogio_);
    mMotivo_.desenhar(janela_, relogio_);
    mBotao_.desenhar(janela_);
    mEncerrar_.desenhar(janela_);

    texto(janela_, "Ao registrar: o espaço deixa de aceitar reservas nesse período e as reservas", 14,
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
