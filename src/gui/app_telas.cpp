#include "gui/app.hpp"

#include <string>

using namespace ui;

// Tudo dentro deste namespace anônimo é visível apenas neste arquivo (.cpp).
namespace {

// Dimensões da janela e da barra lateral (em pixels).
const unsigned LARGURA_JANELA = 1100;
const unsigned ALTURA_JANELA = 680;
const float LARGURA_LATERAL = 210.f;

// Converte um valor em reais (double) para texto no formato "R$ 12,50".
// Evita std::to_string(double) para controlar o formato manualmente.
std::string dinheiro(double valor) {
    // Converte para centavos inteiros; o "+ 0.5" arredonda para o mais próximo.
    long centavosTotal = static_cast<long>(valor * 100 + 0.5);
    long reais = centavosTotal / 100;
    long centavos = centavosTotal % 100;
    std::string resultado = "R$ " + std::to_string(reais) + ",";
    // Garante dois dígitos nos centavos (ex.: 5 -> "05").
    if (centavos < 10) resultado += "0";
    resultado += std::to_string(centavos);
    return resultado;
}


// Converte um número em texto com UMA casa decimal e vírgula (ex.: 4.5 -> "4,5").
// Usada para exibir a nota média das quadras.
std::string decimalTexto(double valor) {
    // Trabalha em décimos inteiros, arredondando para o mais próximo.
    int decimos = static_cast<int>(valor * 10 + 0.5);
    return std::to_string(decimos / 10) + "," + std::to_string(decimos % 10);
}

// Monta o texto de avaliação de uma quadra, ex.: "nota 4,5 (12)"
// ou "sem avaliações" quando ninguém avaliou ainda.
std::string notaDaQuadra(const SistemaGestao& sistema, int quadraId) {
    int quantidade = sistema.contarAvaliacoesDaQuadra(quadraId);
    if (quantidade == 0) return "sem avaliações";
    return "nota " + decimalTexto(sistema.mediaDaQuadra(quadraId)) + " (" +
           std::to_string(quantidade) + ")";
}

// Retorna o nome e a descrição da política de cancelamento da quadra.
// Se a quadra não tiver política associada (ponteiro nulo), devolve "Não definida".
std::string politicaDaQuadra(const Quadra& quadra) {
    const PoliticaCancelamento* politica = quadra.getPolitica();
    if (politica == nullptr) return "Não definida";
    return politica->getNome() + " (" + politica->getDescricao() + ")";
}

// Converte um texto contendo apenas dígitos em inteiro.
// Retorna true e preenche "resultado" se for válido; caso contrário retorna
// false e NÃO altera "resultado".
// Regras: não pode ser vazio, ter mais de 9 caracteres (evita overflow de int)
// nem conter caracteres não numéricos (sinais, espaços, letras).
bool lerInteiro(const std::string& texto, int& resultado) {
    if (texto.empty() || texto.size() > 9) return false;
    int valor = 0;
    for (char caractere : texto) {
        if (caractere < '0' || caractere > '9') return false;
        // Acumula dígito a dígito (base 10).
        valor = valor * 10 + (caractere - '0');
    }
    resultado = valor;
    return true;
}

// Quebra um texto longo em duas partes para caber em "larguraMax" pixels
// (fonte tamanho 16). Retorna a primeira linha e coloca o restante em "resto".
// - Se o texto inteiro já cabe, retorna ele todo e deixa "resto" vazio.
// - Senão, procura o ÚLTIMO espaço cujo trecho anterior ainda cabe na largura.
// - Se não achar nenhum ponto de quebra, retorna o texto inteiro sem quebrar.
std::string primeiraLinha(const std::string& textoCompleto, float larguraMax,
                          std::string& resto) {
    resto.clear();
    if (largura(sfStr(textoCompleto), 16) <= larguraMax) return textoCompleto;

    int corte = -1;  // posição do melhor espaço para quebrar (-1 = nenhum)
    for (int i = 0; i < static_cast<int>(textoCompleto.size()); ++i) {
        if (textoCompleto[i] == ' ') {
            // Este espaço serve como ponto de quebra se o trecho até ele cabe...
            if (largura(sfStr(textoCompleto.substr(0, i)), 16) <= larguraMax) corte = i;
            // ...se não cabe, os próximos espaços também não caberão: para.
            else break;
        }
    }
    if (corte == -1) return textoCompleto;
    resto = textoCompleto.substr(corte + 1);   // tudo depois do espaço
    return textoCompleto.substr(0, corte);     // tudo antes do espaço
}

}  // namespace

// ================================================================== desenho ====

// Ponto de entrada do desenho: chamado a cada quadro do laço principal.
// Limpa a janela, desenha a tela atual e exibe o resultado.
void App::desenhar() {
    janela_.clear(cor::fundo);

    // Telas "cheias" (sem barra lateral): início e acesso do cliente.
    // Cada uma desenha a barra de status (mensagens) e já apresenta o quadro.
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

    // Demais telas: sempre têm a barra lateral de navegação.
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
        // Qualquer outra tela restante é tratada como Manutenção.
        desenharManutencao();
    }
    desenharStatus();
    janela_.display();
}

// Tela inicial: o usuário escolhe entrar como cliente ou como gestor.
void App::desenharInicio() {
    // Tela inicial inspirada no cartão de seleção de perfil enviado como referência.
    const std::string titulo = "Reservas de Espaços Esportivos";
    const std::string subtitulo = "Escolha como deseja acessar.";
    // Textos centralizados horizontalmente: (largura da janela - largura do texto) / 2.
    texto(janela_, titulo, 32,
          (LARGURA_JANELA - largura(sfStr(titulo), 32)) / 2.f, 112, cor::texto, true);
    texto(janela_, subtitulo, 17,
          (LARGURA_JANELA - largura(sfStr(subtitulo), 17)) / 2.f, 164, cor::textoFraco);

    // Os dois cartões clicáveis (botões) de perfil.
    inicioCliente_.desenhar(janela_);
    inicioGestor_.desenhar(janela_);

    // Ícone simples de usuário, desenhado com primitivas nativas da SFML.
    // Cabeça: círculo vazio (só contorno).
    sf::CircleShape cabeca(8.f);
    cabeca.setPosition({207.f, 274.f});
    cabeca.setFillColor(sf::Color::Transparent);
    cabeca.setOutlineColor(cor::destaqueHover);
    cabeca.setOutlineThickness(2.f);
    janela_.draw(cabeca);
    // Corpo: círculo achatado verticalmente (escala 0.62) para parecer ombros.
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
    // Polígono de 6 pontos desenhado manualmente (topo, ombros e ponta inferior).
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

// Tela de identificação do cliente: nome + contato (e-mail ou telefone).
void App::desenharAcessoCliente() {
    // Formulário centralizado e mais abaixo, com espaço entre os campos.
    const std::string identificacao = "IDENTIFICAÇÃO DO CLIENTE";
    const std::string titulo = "Encontre seu próximo espaço esportivo";
    const std::string subtitulo = "Informe seu nome e um contato para associar suas reservas.";
    // Cabeçalho centralizado (rótulo pequeno, título e subtítulo).
    texto(janela_, identificacao, 14,
          (LARGURA_JANELA - largura(sfStr(identificacao), 14)) / 2.f, 118,
          cor::destaqueHover, true);
    texto(janela_, titulo, 25,
          (LARGURA_JANELA - largura(sfStr(titulo), 25)) / 2.f, 148, cor::texto, true);
    texto(janela_, subtitulo, 14,
          (LARGURA_JANELA - largura(sfStr(subtitulo), 14)) / 2.f, 190, cor::textoFraco);

    // Painel do formulário (x, y, largura, altura) com borda de 1 px.
    retangulo(janela_, {320, 235, 460, 365}, cor::painel, cor::borda, 1);
    texto(janela_, "Nome completo", 14, 350, 263, cor::textoFraco);
    cNome_.desenhar(janela_, relogio_);   // campo de texto (usa o relógio p/ o cursor piscando)
    texto(janela_, "E-mail ou telefone", 14, 350, 363, cor::textoFraco);
    cEmail_.desenhar(janela_, relogio_);
    cBotao_.desenhar(janela_);            // botão de confirmar
    cVoltar_.desenhar(janela_);           // botão de voltar à tela inicial
    const std::string dica = "Já tem cadastro? Use o mesmo nome e contato.";
    texto(janela_, dica, 13,
          (LARGURA_JANELA - largura(sfStr(dica), 13)) / 2.f, 620, cor::textoFraco);
}

// Tela de escolha de modalidade esportiva (grade 3x2 de cartões).
void App::desenharModalidades() {
    texto(janela_, "Nova reserva", 26, 230, 24, cor::texto, true);
    texto(janela_, "Escolha sua modalidade", 31, 230, 66, cor::texto, true);
    texto(janela_, "Encontre espaços preparados para a modalidade que você deseja praticar.",
          15, 232, 108, cor::textoFraco);
    // Dados fixos dos 6 cartões: título, descrição, inicial do "ícone" e posição.
    const char* titulos[6] = {"Futebol Society", "Tênis", "Beach Tennis", "Basquete",
                              "Vôlei", "Handebol"};
    const char* descricoes[6] = {"Gramado e estrutura completa.", "Saibro e quadras rápidas.",
                                 "Areia tratada para partidas em dupla.", "Quadras oficiais e street.",
                                 "Jogos e partidas em equipe.", "Espaço para treinos e partidas."};
    const char iniciais[6] = {'F', 'T', 'B', 'B', 'V', 'H'};
    // Coordenadas (x, y) do canto de cada cartão: 3 colunas x 2 linhas.
    const float xs[6] = {230, 510, 790, 230, 510, 790};
    const float ys[6] = {125, 125, 125, 280, 280, 280};
    for (int i = 0; i < 6; ++i) {
        modalidadeBotoes_[i].desenhar(janela_);  // fundo/área clicável do cartão
        // Quadradinho com a letra inicial, funcionando como ícone.
        retangulo(janela_, {xs[i] + 16, ys[i] + 18, 38, 38}, cor::campo, cor::borda, 1);
        texto(janela_, std::string(1, iniciais[i]), 20, xs[i] + 28, ys[i] + 23,
              cor::destaque, true);
        texto(janela_, titulos[i], 17, xs[i] + 16, ys[i] + 66, cor::texto, true);
        texto(janela_, descricoes[i], 12, xs[i] + 16, ys[i] + 98, cor::textoFraco);
    }
}

// Barra lateral: marca, perfil, menu de navegação, data/hora simuladas (gestor)
// e contadores gerais do sistema.
void App::desenharLateral() {
    retangulo(janela_, {0, 0, LARGURA_LATERAL, float(ALTURA_JANELA)}, cor::lateral);
    texto(janela_, "Reservas", 26, 20, 24, cor::texto, true);
    texto(janela_, "Esportivos", 16, 22, 62, cor::textoFraco);
    texto(janela_, perfil_ == PerfilAcesso::Cliente ? "PERFIL CLIENTE" : "PERFIL GESTOR",
          12, 20, 88, cor::ok, true);

    // Descobre qual item do menu deve aparecer destacado, conforme perfil e tela.
    // -1 significa que nenhum item fica marcado.
    int indiceAtivo = -1;
    if (perfil_ == PerfilAcesso::Cliente) {
        // Menu do cliente: 0 = nova reserva, 1 = minhas reservas, 2 = avaliações.
        if (tela_ == Tela::Modalidades || tela_ == Tela::Quadras || tela_ == Tela::NovaReserva) indiceAtivo = 0;
        else if (tela_ == Tela::Reservas) indiceAtivo = 1;
        else if (tela_ == Tela::Avaliacoes) indiceAtivo = 2;
    } else {
        // Menu do gestor: 0 = espaços, 1 = novo espaço, 2 = reservas,
        // 3 = avaliações, 4 = clientes.
        if (tela_ == Tela::Quadras || tela_ == Tela::ConfigurarQuadra) indiceAtivo = 0;
        else if (tela_ == Tela::NovaQuadra) indiceAtivo = 1;
        else if (tela_ == Tela::Reservas) indiceAtivo = 2;
        else if (tela_ == Tela::Avaliacoes) indiceAtivo = 3;
        else if (tela_ == Tela::Clientes) indiceAtivo = 4;
    }
    // Quantidade de botões do menu varia com o perfil (4 para cliente, 6 para gestor).
    const int quantidadeMenu = perfil_ == PerfilAcesso::Cliente ? 4 : 6;
    for (int i = 0; i < quantidadeMenu; i++) {
        menu_[i].setMarcado(i == indiceAtivo);
        menu_[i].desenhar(janela_);
    }

    // Só o gestor enxerga/edita a data e a hora "atuais" do sistema
    // (usadas para concluir reservas, registrar faltas etc.).
    if (perfil_ == PerfilAcesso::Gestor) {
        texto(janela_, "Data de hoje", 14, 17, 442, cor::textoFraco);
        hojeCampo_.desenhar(janela_, relogio_);
        texto(janela_, "Hora de agora (0 a 23)", 14, 17, 506, cor::textoFraco);
        horaCampo_.desenhar(janela_, relogio_);
    }

    // Resumo dos totais no rodapé da lateral.
    texto(janela_, "Clientes: " + std::to_string(sistema_.getQtdClientes()), 14, 20, 574,
          cor::textoFraco);
    texto(janela_, "Espaços: " + std::to_string(sistema_.getQtdQuadras()), 14, 20, 598,
          cor::textoFraco);
    texto(janela_, "Reservas ativas: " + std::to_string(sistema_.contarReservasAtivas()), 14, 20,
          630, cor::textoFraco);
}

// Lista de clientes cadastrados (gestor pode desbloquear clientes).
void App::desenharClientes() {
    texto(janela_, "Clientes cadastrados", 26, 230, 24, cor::texto, true);
    texto(janela_, "Consulte os clientes que se identificaram no sistema.",
          15, 230, 62, cor::textoFraco);
    cLista_.desenhar(janela_);
    // Ações administrativas: apenas para o gestor.
    if (perfil_ == PerfilAcesso::Gestor) {
        cDesbloquear_.desenhar(janela_);
        texto(janela_, "O cadastro é feito pelo próprio cliente ao acessar o sistema.",
              14, 580, 578, cor::textoFraco);
    }
}

// Tela do gestor para configurar um espaço: preço, situação (ativo/inativo),
// estratégia de preço e períodos de manutenção.
void App::desenharConfigurarQuadra() {
    texto(janela_, "Configurar espaço", 26, 230, 20, cor::texto, true);
    configVoltar_.desenhar(janela_);
    // Busca a quadra selecionada na lista; pode não existir (ponteiro nulo).
    const Quadra* q = sistema_.buscarQuadra(qLista_.selecionadoId());
    if (q == nullptr) {
        texto(janela_, "Nenhum espaço selecionado.", 16, 230, 85, cor::textoFraco);
        return;
    }
    // Situação exibida: inativa > em manutenção > disponível (nessa ordem de prioridade).
    const std::string situacao = !q->isAtiva() ? "INATIVA" :
        (sistema_.quadraEmManutencao(q->getId()) ? "EM MANUTENÇÃO" : "DISPONÍVEL");
    // Cabeçalho com os dados principais do espaço.
    retangulo(janela_, {230, 72, 850, 78}, cor::painel, cor::borda, 1);
    texto(janela_, q->getNome() + "  |  " + nomeTipoQuadra(q->getTipo(0)) +
          "  |  " + dinheiro(q->getPrecoHora()) + "/hora  |  " + situacao,
          16, 248, 82, cor::texto, true);
    texto(janela_, q->getLocalizacao() + "  |  " + notaDaQuadra(sistema_, q->getId()),
          13, 248, 108, cor::textoFraco);
    texto(janela_, "Categoria: " + q->getCategoria() + "  |  Política de cancelamento: " +
          politicaDaQuadra(*q), 13, 248, 130, cor::textoFraco);

    // Bloco: alterar o nome do espaço.
    texto(janela_, "NOME DO ESPAÇO", 13, 230, 160, cor::texto, true);
    qEdNome_.desenhar(janela_, relogio_);
    qRenomear_.desenhar(janela_);

    // Bloco: alterar o preço por hora.
    texto(janela_, "PREÇO DO ESPAÇO", 13, 230, 236, cor::texto, true);
    texto(janela_, "Novo preço por hora (R$)", 12, 230, 258, cor::textoFraco);
    qEdPreco_.desenhar(janela_, relogio_);
    qAtualizarPreco_.desenhar(janela_);

    // Bloco: ativar/desativar e excluir o espaço.
    texto(janela_, "SITUAÇÃO", 13, 230, 315, cor::texto, true);
    qAlternar_.desenhar(janela_);
    qExcluir_.desenhar(janela_);

    // Bloco: escolha da estratégia de preço (3 opções) e botão de aplicar.
    texto(janela_, "ESTRATÉGIA DE PREÇO", 13, 690, 205, cor::texto, true);
    for (int i = 0; i < 3; ++i) qEstrategias_[i].desenhar(janela_);
    qAplicar_.desenhar(janela_);

    // Bloco: manutenção (lista de períodos + formulário para registrar/encerrar).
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

// Vitrine de espaços (cartões). O cliente reserva; o gestor configura.
void App::desenharQuadras() {
    texto(janela_, "Encontre seu espaço esportivo", 27, 230, 22, cor::texto, true);
    // O subtítulo muda conforme o perfil.
    texto(janela_, perfil_ == PerfilAcesso::Cliente
          ? "Escolha um espaço para jogar e faça sua reserva."
          : "Todos os espaços cadastrados. Selecione um para configurar.",
          15, 230, 60, cor::textoFraco);
    qLista_.desenharCartoes(janela_);
    const Quadra* q = sistema_.buscarQuadra(qLista_.selecionadoId());
    if (q != nullptr) {
        // Um espaço só pode ser reservado se estiver ativo e fora de manutenção.
        const bool reservavel = q->isAtiva() && !sistema_.quadraEmManutencao(q->getId());
        // Rótulo do botão de ação depende do perfil e da disponibilidade.
        vitrineAcao_.setRotulo(perfil_ == PerfilAcesso::Gestor ? "Configurar espaço" :
                               (reservavel ? "Reservar espaço" : "Indisponível"));
        vitrineAcao_.desenhar(janela_);
    } else {
        // Nenhum cartão selecionado ainda: orienta o usuário.
        texto(janela_, "Selecione um cartão para continuar.", 14, 230, 590, cor::textoFraco);
    }
}

// Formulário do gestor para cadastrar um novo espaço esportivo.
void App::desenharNovaQuadra() {
    texto(janela_, "Cadastrar novo espaço esportivo", 26, 230, 24, cor::texto, true);
    texto(janela_, "Preencha os dados do espaço e escolha as modalidades atendidas.",
          14, 230, 58, cor::textoFraco);
    retangulo(janela_, {230, 88, 850, 520}, cor::painel, cor::borda, 1);
    texto(janela_, "Nome do espaço", 14, 250, 104, cor::textoFraco);
    qNome_.desenhar(janela_, relogio_);
    // Preço e localização ficam lado a lado na mesma linha.
    texto(janela_, "Preço por hora (R$)", 14, 250, 160, cor::textoFraco);
    texto(janela_, "Localização", 14, 410, 160, cor::textoFraco);
    qPreco_.desenhar(janela_, relogio_);
    qLocal_.desenhar(janela_, relogio_);

    // Seleção de categoria (4 opções) e de política de cancelamento (3 opções).
    texto(janela_, "Categoria", 14, 250, 216, cor::textoFraco);
    for (int i = 0; i < 4; i++) qCategorias_[i].desenhar(janela_);
    texto(janela_, "Política de cancelamento", 14, 250, 328, cor::textoFraco);
    for (int i = 0; i < 3; i++) qPoliticas_[i].desenhar(janela_);
    // Modalidades atendidas: 11 caixas de seleção (múltipla escolha).
    texto(janela_, "Modalidades atendidas (selecione ao menos uma)",
          14, 250, 418, cor::textoFraco);
    for (int i = 0; i < 11; i++) {
        qModalidades_[i].desenhar(janela_);
    }
    qBotao_.desenhar(janela_);
}

// Tela de nova reserva: mostra o espaço escolhido, pede data/hora/duração
// e calcula o valor estimado (aplicando cupom de desconto, se houver).
void App::desenharNovaReserva() {
    texto(janela_, "Nova reserva", 26, 230, 24, cor::texto, true);
    rVoltarModalidades_.desenhar(janela_);
    // Cliente logado (pode ser nulo se não identificado).
    const Cliente* clienteLogado = sistema_.buscarCliente(clienteAtualId_);
    const std::string nomeCliente = clienteLogado ? clienteLogado->getNome() : "Cliente não identificado";
    const Quadra* quadra = sistema_.buscarQuadra(rQuadras_.selecionadoId());
    texto(janela_, "Cliente: " + nomeCliente, 15, 230, 70, cor::destaque, true);

    // Sem espaço selecionado não há o que reservar: avisa e encerra o desenho.
    if (quadra == nullptr) {
        texto(janela_, "Nenhum espaço selecionado. Volte à vitrine e escolha um espaço.",
              15, 230, 120, cor::erro);
        return;
    }
    retangulo(janela_, {230, 112, 850, 88}, cor::painel, cor::borda, 1);
    // Junta as modalidades do espaço separadas por vírgula ("Tênis, Vôlei").
    std::string modalidades;

    for (int i = 0; i < quadra->getQtdTipos(); i++) {
    if (i > 0) {
        modalidades += ", ";
    }

    modalidades += nomeTipoQuadra(quadra->getTipo(i));
    }

    // Resumo do espaço selecionado.
    texto(janela_, quadra->getNome() + "  |  " + modalidades,
      17, 248, 125, cor::texto, true);
    texto(janela_, quadra->getLocalizacao() + "  |  " + dinheiro(quadra->getPrecoHora()) + "/hora",
          14, 248, 158, cor::textoFraco);
    texto(janela_, "Categoria: " + quadra->getCategoria() + "  |  Cancelamento: " +
          politicaDaQuadra(*quadra), 13, 248, 180, cor::textoFraco);

    // Campos do formulário: data, hora de início e duração.
    texto(janela_, "Escolha data, horário e duração", 18, 230, 238, cor::texto, true);
    texto(janela_, "Data (DD/MM/AAAA)", 14, 230, 278, cor::textoFraco);
    texto(janela_, "Início (hora)", 14, 430, 278, cor::textoFraco);
    texto(janela_, "Duração (h)", 14, 570, 278, cor::textoFraco);
    rData_.desenhar(janela_, relogio_);
    rHora_.desenhar(janela_, relogio_);
    rDuracao_.desenhar(janela_, relogio_);

    // --- Cálculo do valor estimado, atualizado a cada quadro conforme o usuário digita ---
    std::string estimado = "Valor estimado: -";  // padrão quando os dados são inválidos
    std::string cupom = "";
    const Cliente* cliente = sistema_.buscarCliente(clienteAtualId_);
    int inicio = 0;
    int duracao = 1;  // duração padrão se o campo estiver vazio ou inválido
    bool inicioOk = lerInteiro(rHora_.valor(), inicio);
    // Se a duração não for numérica, lerInteiro não altera "duracao" (continua 1).
    if (!rDuracao_.valor().empty()) lerInteiro(rDuracao_.valor(), duracao);
    // Só calcula se: hora válida (0..23), duração >= 1 e a reserva termina até 24h.
    if (inicioOk && inicio <= 23 && duracao >= 1 && inicio + duracao <= 24) {
        // O preço depende da duração e da hora de início (estratégia de preço da quadra).
        double valor = quadra->calcularValorReserva(duracao, inicio);
        // Aplica o cupom de desconto da próxima reserva do cliente, se existir.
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

// Lista de reservas. Cliente vê as suas; gestor vê todas e pode concluir,
// registrar falta ou cancelar.
void App::desenharReservas() {
    texto(janela_, perfil_ == PerfilAcesso::Cliente ? "Minhas reservas" : "Reservas recebidas",
          26, 230, 24, cor::texto, true);
    // Mensagens de ajuda conforme o perfil.
    if (perfil_ == PerfilAcesso::Cliente && clienteAtualId_ == -1) {
        // Cliente sem identificação (id -1): orienta a selecionar o cadastro.
        texto(janela_, "Selecione seu cadastro na opção 'Meu cadastro' para consultar suas reservas.",
              14, 230, 57, cor::textoFraco);
    } else if (perfil_ == PerfilAcesso::Gestor) {
    texto(janela_,
          "Concluir e Registrar falta só valem para reservas que já começaram (veja a data e a hora na lateral).",
          13, 230, 57, cor::textoFraco);
    }
    vLista_.desenhar(janela_);
    // Concluir e registrar falta são ações exclusivas do gestor.
    if (perfil_ == PerfilAcesso::Gestor) {
        vConcluir_.desenhar(janela_);
        vFalta_.desenhar(janela_);
    }
    // Cancelar está disponível para ambos os perfis.
    vCancelar_.desenhar(janela_);
}

// Avaliações: o cliente avalia espaços; o gestor apenas consulta as recebidas.
void App::desenharAvaliacoes() {
    texto(janela_, "Avaliações", 26, 230, 24, cor::texto, true);

    if (perfil_ == PerfilAcesso::Cliente) {
        // Passo 1: escolher o espaço; passo 2: nota (1 a 5) e comentário opcional.
        texto(janela_, "Escolha o espaço que deseja avaliar", 15, 230, 82, cor::textoFraco);
        aQuadras_.desenhar(janela_);
        texto(janela_, "Dê uma nota de 1 a 5 e, se quiser, escreva um comentário",
              15, 230, 295, cor::textoFraco);
        aNota_.desenhar(janela_, relogio_);
        aComentario_.desenhar(janela_, relogio_);
        aBotao_.desenhar(janela_);
        // Regras exibidas ao usuário.
        texto(janela_, "Você pode avaliar cada espaço uma vez.",
              13, 230, 385, cor::textoFraco);
        texto(janela_,
              "Notas 1 ou 2 registram uma reclamação e podem gerar um cupom de compensação.",
              13, 230, 407, cor::textoFraco);
    } else {
        // Gestor: somente leitura.
        texto(janela_, "Avaliações recebidas", 15, 230, 82, cor::textoFraco);
        aLista_.desenhar(janela_);
    }
}

// Tela de manutenção de espaços (versão com seleção de espaço + lista de
// manutenções). Registra períodos em que o espaço fica indisponível.
void App::desenharManutencao() {
    texto(janela_, "Manutenção de espaços esportivos", 26, 230, 24, cor::texto, true);
    texto(janela_, "1. Escolha o espaço", 15, 230, 82, cor::textoFraco);
    texto(janela_, "Manutenções registradas", 15, 660, 82, cor::textoFraco);
    mQuadras_.desenhar(janela_);
    mLista_.desenhar(janela_);

    // Passo 2: período (início/fim) e motivo da manutenção.
    texto(janela_, "2. Período e motivo", 15, 230, 322, cor::textoFraco);
    mInicio_.desenhar(janela_, relogio_);
    mFim_.desenhar(janela_, relogio_);
    mMotivo_.desenhar(janela_, relogio_);
    mBotao_.desenhar(janela_);
    mEncerrar_.desenhar(janela_);

    // Aviso das consequências de registrar uma manutenção (texto em duas linhas).
    texto(janela_, "Ao registrar: o espaço deixa de aceitar reservas nesse período e as reservas", 14,
          230, 480, cor::textoFraco);
    texto(janela_, "confirmadas dentro do período são canceladas com reembolso total; os clientes ganham cupom de 10%.",
          14, 230, 500, cor::textoFraco);
}

// Barra de status inferior: mostra a mensagem atual (sucesso ou erro).
// A mensagem some sozinha depois de 8 segundos. Se for longa, usa duas linhas.
void App::desenharStatus() {
    // Nada a mostrar.
    if (msg_.empty()) {
        return;
    }
    // Expirou (mais de 8 s desde que foi definida): limpa e não desenha.
    if (msgRelogio_.getElapsedTime().asSeconds() > 8.f) {
        msg_ = "";
        return;
    }
    // Fundo da barra e uma faixa lateral colorida (verde = ok, vermelho = erro).
    retangulo(janela_, {230, 620, 850, 52}, cor::painel);
    retangulo(janela_, {230, 620, 5, 52}, msgOk_ ? cor::ok : cor::erro);

    sf::Color corTexto = msgOk_ ? cor::ok : cor::erro;
    std::string resto;
    // Separa em até duas linhas, de no máximo 820 px de largura.
    std::string linha1 = primeiraLinha(msg_, 820, resto);
    if (resto.empty()) {
        // Cabe em uma linha só: centralizada verticalmente na barra.
        // ajustar() corta o texto se ainda passar da largura.
        sf::Text t = criarTexto(ajustar(sfStr(linha1), 16, 820), 16);
        t.setFillColor(corTexto);
        t.setPosition({248, 635});
        janela_.draw(t);
    } else {
        // Duas linhas: a segunda também passa por ajustar() para não estourar a barra.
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