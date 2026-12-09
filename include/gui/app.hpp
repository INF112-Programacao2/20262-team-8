#ifndef APP_HPP
#define APP_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include "sistema/sistemagestao.hpp"
#include "gui/widgets.hpp"

// As regras de negócio permanecem na fachada SistemaGestao.
class App {
public:

    App();

    void executar();

private:
    enum class Tela { Clientes = 0, Quadras, ConfigurarQuadra, NovaQuadra, NovaReserva, Reservas, Avaliacoes, Manutencao, Inicio, Modalidades, AcessoCliente };
    enum class PerfilAcesso { Nenhum, Cliente, Gestor };

    // ciclo principal
    void tratarEvento(const sf::Event& e);
    bool tratarTelaInicialOuAcesso(const sf::Event& e);
    bool tratarMenu(const sf::Event& e, ui::TextField* campos[]);
    bool tratarTelaVitrine(const sf::Event& e);
    bool tratarTelaConfiguracao(const sf::Event& e);
    bool tratarVoltarModalidades(const sf::Event& e);
    void tratarNavegacaoPorTeclado(const sf::Event& e, ui::TextField* campos[]);
    void tratarConteudoDaTela(const sf::Event& e);
    void sincronizarRelogioSimulado();
    void desenhar();

    // desenho de cada tela
    void desenharInicio();
    void desenharModalidades();
    void desenharAcessoCliente();
    void desenharLateral();
    void configurarPerfil(PerfilAcesso perfil);
    void voltarInicio();
    void desenharClientes();
    void desenharQuadras();
    void desenharConfigurarQuadra();
    void desenharNovaQuadra();
    void desenharNovaReserva();
    void desenharReservas();
    void desenharAvaliacoes();
    void desenharManutencao();
    void desenharStatus();

    // ações (chamam o SistemaGestao e mostram o resultado na barra de status)
    void acaoCadastrarCliente();
    void acaoAcessarCliente();
    void acaoDesbloquearCliente();
    void acaoCadastrarQuadra();
    void acaoAlternarQuadra();
    void acaoRenomearQuadra();
    void acaoAtualizarPreco();
    void acaoExcluirQuadra();
    void carregarCamposQuadraSelecionada();
    void acaoAplicarEstrategia();
    void acaoCriarReserva();
    void acaoConcluirReserva();
    void acaoRegistrarFalta();
    void acaoCancelarReserva();
    void acaoAvaliar();
    void acaoRegistrarManutencao();
    void acaoEncerrarManutencao();

    void atualizarListas();
    void atualizarReservasDoCliente();  // lista de reservas do cliente selecionado
    void mensagem(const std::string& texto, bool sucesso);
    void mensagemComAviso(const std::string& texto);  // texto + efeitos do sistema
    int camposDaTela(ui::TextField* campos[]);  // preenche o vetor e devolve a quantidade
    void selecionarCategoria(int indice);
    void selecionarPolitica(int indice);
    void selecionarEstrategia(int indice);

    sf::RenderWindow janela_;
    sf::Clock relogio_;
    SistemaGestao sistema_;
    Tela tela_;
    PerfilAcesso perfil_;
    int clienteAtualId_;
    int modalidadeSelecionada_;  // -1 = nenhuma; demais valores seguem TipoQuadra

    // Barra lateral
    ui::Button menu_[7];
    ui::Button inicioCliente_, inicioGestor_;
    ui::Button modalidadeBotoes_[7];
    ui::TextField hojeCampo_, horaCampo_;

    // Clientes
    ui::TextField cNome_, cEmail_;
    ui::Button cBotao_, cVoltar_, cDesbloquear_;
    ui::ListView cLista_, cReservas_;

    // Quadras
    ui::TextField qNome_, qPreco_, qLocal_;
    ui::TextField qEdNome_, qEdPreco_;
    int qIdEdicaoCarregado_;
    bool confirmarExclusaoQuadra_;
    ui::Checkbox qCategorias_[4];
    ui::Checkbox qPoliticas_[3];
    ui::Checkbox qModalidades_[11];
    ui::Checkbox qEstrategias_[3];
    ui::Button qBotao_, qAlternar_, qAplicar_, qRenomear_, qAtualizarPreco_, qExcluir_;
    ui::ListView qLista_;
    ui::Button vitrineAcao_, configVoltar_;

    // Nova reserva
    ui::ListView rClientes_, rQuadras_;
    ui::TextField rData_, rHora_, rDuracao_;
    ui::Button rBotao_;
    ui::Button rVoltarModalidades_;

    // Reservas
    ui::ListView vLista_;
    ui::Button vConcluir_, vFalta_, vCancelar_;

    // Avaliações
    ui::ListView aReservas_, aLista_, aQuadras_;
    ui::TextField aNota_, aComentario_;
    ui::Button aBotao_;

    // Manutenção
    ui::ListView mQuadras_, mLista_;
    ui::TextField mInicio_, mFim_, mMotivo_;
    ui::Button mBotao_, mEncerrar_;

    // barra de status
    std::string msg_;
    bool msgOk_;
    sf::Clock msgRelogio_;
};

#endif
