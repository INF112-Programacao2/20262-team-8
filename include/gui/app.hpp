#ifndef APP_HPP
#define APP_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include "sistema/sistemagestao.hpp"
#include "gui/widgets.hpp"

class App {
public:
    App();
    void executar();

private:
    enum class Tela { Clientes = 0, Quadras, NovaReserva, Reservas, Avaliacoes, Manutencao };

    // ciclo principal
    void tratarEvento(const sf::Event& e);
    void desenhar();

    // desenho de cada tela
    void desenharLateral();
    void desenharClientes();
    void desenharQuadras();
    void desenharNovaReserva();
    void desenharReservas();
    void desenharAvaliacoes();
    void desenharManutencao();
    void desenharStatus();

    // ações (chamam o SistemaGestao e mostram o resultado na barra de status)
    void acaoCadastrarCliente();
    void acaoDesbloquearCliente();
    void acaoCadastrarQuadra();
    void acaoAlternarQuadra();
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

    // Barra lateral
    ui::Button menu_[6];
    ui::TextField hojeCampo_, horaCampo_;

    // Clientes
    ui::TextField cNome_, cEmail_;
    ui::Button cBotao_, cDesbloquear_;
    ui::ListView cLista_, cReservas_;

    // Quadras
    ui::TextField qNome_, qPreco_, qLocal_;
    ui::Checkbox qCategorias_[4];
    ui::Checkbox qPoliticas_[3];
    ui::Checkbox qModalidades_[7];
    ui::Checkbox qEstrategias_[3];
    ui::Button qBotao_, qAlternar_, qAplicar_;
    ui::ListView qLista_;

    // Nova reserva
    ui::ListView rClientes_, rQuadras_;
    ui::TextField rData_, rHora_, rDuracao_;
    ui::Button rBotao_;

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
