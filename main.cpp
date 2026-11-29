#include "sistema/sistemagestao.hpp"
#include "sistema/processadorLote.hpp"
#include "enums/Categoria.hpp"
#include "enums/TipoEstrategia.hpp"
#include "enums/TipoPolitica.hpp"
#include "enums/TipoQuadra.hpp"

#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// O sistema nao le o relogio sozinho: a interface de terminal copia a data e a hora
// locais do computador para ele antes de cada operacao.
void sincronizarRelogio(SistemaGestao& sistema) {
    const std::time_t agora = std::time(nullptr);
    const std::tm* local = std::localtime(&agora);
    if (local == nullptr) {
        return;
    }
    char data[11];
    if (std::strftime(data, sizeof(data), "%Y-%m-%d", local) == 10) {
        sistema.definirDataHoje(data);
    }
    sistema.definirHoraAgora(local->tm_hour);
}

std::string dinheiro(double valor) {
    std::ostringstream texto;
    texto << "R$ " << std::fixed << std::setprecision(2) << valor;
    return texto.str();
}

void mostrarErro(const SistemaGestao& sistema) {
    std::cout << sistema.getUltimoErro() << '\n';
}

void mostrarAviso(const SistemaGestao& sistema) {
    if (!sistema.getUltimoAviso().empty()) {
        std::cout << sistema.getUltimoAviso() << '\n';
    }
}

// Modo headless (em lote): ./reservas_cli entrada.txt saida.txt
int executarLote(const std::string& arquivoEntrada, const std::string& arquivoSaida) {
    SistemaGestao sistema;
    ProcessadorLote lote(sistema);
    if (!lote.processar(arquivoEntrada, arquivoSaida)) {
        std::cerr << lote.getErro() << '\n';
        return 1;
    }
    std::cout << "Comandos executados: " << lote.getQtdComandos()
              << " (com erro: " << lote.getQtdErros() << ")\n"
              << "Log gravado em " << arquivoSaida << '\n';
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc == 3) {
        return executarLote(argv[1], argv[2]);
    }
    if (argc != 1) {
        std::cerr << "Uso: " << argv[0] << "                    (menu interativo)\n"
                  << "     " << argv[0] << " entrada.txt saida.txt  (modo em lote)\n";
        return 1;
    }

    SistemaGestao sistema;
    bool executando = true;

    auto lerTexto = [](const std::string& prompt, std::string& valor) {
        while (true) {
            std::cout << prompt;
            if (!std::getline(std::cin, valor)) {
                return false;
            }
            if (valor.find_first_not_of(" \t\r\n") != std::string::npos) {
                return true;
            }
            std::cout << "O valor nao pode ficar vazio.\n";
        }
    };

    auto lerInteiro = [](const std::string& prompt, int minimo, int maximo, int& valor) {
        while (true) {
            std::string entrada;
            std::cout << prompt;
            if (!std::getline(std::cin, entrada)) {
                return false;
            }

            std::istringstream fluxo(entrada);
            char extra;
            if ((fluxo >> valor) && !(fluxo >> extra)) {
                if (valor >= minimo && valor <= maximo) {
                    return true;
                }
                std::cout << "Valor fora do intervalo permitido.\n";
            } else {
                std::cout << "Digite um numero inteiro valido.\n";
            }
        }
    };

    while (executando) {
        sincronizarRelogio(sistema);

        std::cout << "\n=== Gerenciador de Reservas ===\n"
                  << "Hoje: " << sistema.getDataHoje() << ", " << sistema.getHoraAgora() << "h\n"
                  << "1 - Cadastrar cliente\n"
                  << "2 - Cadastrar quadra\n"
                  << "3 - Criar reserva\n"
                  << "4 - Listar clientes e quadras\n"
                  << "5 - Listar reservas ativas\n"
                  << "6 - Cancelar reserva\n"
                  << "7 - Concluir reserva\n"
                  << "8 - Registrar falta\n"
                  << "9 - Avaliar reserva concluida\n"
                  << "10 - Registrar manutencao\n"
                  << "11 - Encerrar manutencao\n"
                  << "0 - Sair\n";

        int opcao;
        if (!lerInteiro("Escolha uma opcao: ", 0, 11, opcao) || opcao == 0) {
            break;
        }

        if (opcao == 1) {
            std::string nome;
            std::string email;
            if (!lerTexto("Nome do cliente: ", nome) ||
                !lerTexto("Email do cliente: ", email)) {
                break;
            }
            const int clienteId = sistema.cadastrarCliente(nome, email);
            if (clienteId < 0) {
                mostrarErro(sistema);
            } else {
                std::cout << "Cliente cadastrado. ID: " << clienteId << '\n';
            }
        } else if (opcao == 2) {
            std::string nome;
            std::string localizacao;
            if (!lerTexto("Nome da quadra: ", nome) ||
                !lerTexto("Localizacao: ", localizacao)) {
                break;
            }

            double preco;
            while (true) {
                std::string entrada;
                std::cout << "Preco por hora (use ponto para casas decimais): R$ ";
                if (!std::getline(std::cin, entrada)) {
                    executando = false;
                    break;
                }
                std::istringstream fluxo(entrada);
                char extra;
                if ((fluxo >> preco) && !(fluxo >> extra) &&
                    std::isfinite(preco) && preco > 0) {
                    break;
                }
                std::cout << "Digite um preco valido maior que zero.\n";
            }
            if (!executando) {
                break;
            }

            const TipoQuadra tiposDisponiveis[Quadra::MAX_TIPOS] = {
                TipoQuadra::Futebol, TipoQuadra::Basquete, TipoQuadra::Volei,
                TipoQuadra::Tenis, TipoQuadra::BeachTennis, TipoQuadra::Padel,
                TipoQuadra::Handebol
            };
            TipoQuadra modalidades[Quadra::MAX_TIPOS];
            int qtdModalidades = 0;
            std::cout << "Modalidades:\n";
            for (int i = 0; i < Quadra::MAX_TIPOS; ++i) {
                std::cout << i + 1 << " - " << nomeTipoQuadra(tiposDisponiveis[i]) << '\n';
            }
            std::cout << "Informe 0 quando terminar.\n";

            while (true) {
                int modalidade;
                if (!lerInteiro("Escolha uma modalidade: ", 0, Quadra::MAX_TIPOS, modalidade)) {
                    executando = false;
                    break;
                }
                if (modalidade == 0) {
                    break;
                }
                const TipoQuadra selecionada = tiposDisponiveis[modalidade - 1];
                bool jaSelecionada = false;
                for (int i = 0; i < qtdModalidades; ++i) {
                    if (modalidades[i] == selecionada) {
                        jaSelecionada = true;
                        break;
                    }
                }
                if (!jaSelecionada) {
                    modalidades[qtdModalidades] = selecionada;
                    ++qtdModalidades;
                }
            }
            if (!executando) {
                break;
            }
            if (qtdModalidades == 0) {
                std::cout << "Selecione ao menos uma modalidade; quadra nao cadastrada.\n";
                continue;
            }

            const Categoria categoriasDisponiveis[] = {
                Categoria::Simples, Categoria::Coberta,
                Categoria::Iluminada, Categoria::Premium
            };
            std::cout << "Categorias:\n"
                      << "1 - Simples (sem adicional)\n"
                      << "2 - Coberta (+15%)\n"
                      << "3 - Iluminada (+R$ 10/h a partir das 18h)\n"
                      << "4 - Premium (coberta e iluminada)\n";
            int categoria;
            if (!lerInteiro("Escolha a categoria: ", 1, 4, categoria)) {
                break;
            }

            const TipoEstrategia estrategiasDisponiveis[] = {
                TipoEstrategia::Padrao, TipoEstrategia::Mensalista, TipoEstrategia::Pico
            };
            std::cout << "Estrategias de preco:\n"
                      << "1 - Padrao (preco por hora)\n"
                      << "2 - Mensalista (15% de desconto)\n"
                      << "3 - Horario de pico (+20% entre 18h e 22h)\n";
            int estrategia;
            if (!lerInteiro("Escolha a estrategia de preco: ", 1, 3, estrategia)) {
                break;
            }

            const TipoPolitica politicasDisponiveis[] = {
                TipoPolitica::Flexivel, TipoPolitica::Moderada, TipoPolitica::Rigida
            };
            std::cout << "Politicas de cancelamento:\n"
                      << "1 - Flexivel (100% com 1 dia ou mais; 50% no mesmo dia)\n"
                      << "2 - Moderada (100% com 3 dias ou mais; 50% com 1-2 dias)\n"
                      << "3 - Rigida (50% com 7 dias ou mais)\n";
            int politica;
            if (!lerInteiro("Escolha a politica: ", 1, 3, politica)) {
                break;
            }

            const int quadraId = sistema.cadastrarQuadra(
                nome, localizacao, preco, categoriasDisponiveis[categoria - 1],
                modalidades, qtdModalidades, politicasDisponiveis[politica - 1]);
            if (quadraId < 0) {
                mostrarErro(sistema);
                continue;
            }
            // A estrategia de preco e definida depois que a quadra existe.
            if (!sistema.definirEstrategiaQuadra(quadraId, estrategiasDisponiveis[estrategia - 1])) {
                mostrarErro(sistema);
            }
            std::cout << "Quadra cadastrada. ID: " << quadraId << '\n';
        } else if (opcao == 3) {
            if (sistema.getQtdClientes() == 0 || sistema.getQtdQuadras() == 0) {
                std::cout << "Cadastre ao menos um cliente e uma quadra antes de reservar.\n";
                continue;
            }

            std::cout << "\nClientes:\n";
            for (int i = 0; i < sistema.getQtdClientes(); ++i) {
                const Cliente* cliente = sistema.getCliente(i);
                std::cout << i + 1 << " - " << cliente->getNome()
                          << " (" << cliente->getEmail() << ")\n";
            }
            int indiceCliente;
            if (!lerInteiro("Numero do cliente: ", 1, sistema.getQtdClientes(), indiceCliente)) {
                break;
            }

            std::cout << "\nQuadras:\n";
            for (int i = 0; i < sistema.getQtdQuadras(); ++i) {
                const Quadra* quadra = sistema.getQuadra(i);
                std::cout << i + 1 << " - " << quadra->getNome()
                          << " | " << quadra->getLocalizacao()
                          << " | " << dinheiro(quadra->getPrecoHora()) << "/hora\n";
            }
            int indiceQuadra;
            if (!lerInteiro("Numero da quadra: ", 1, sistema.getQtdQuadras(), indiceQuadra)) {
                break;
            }

            std::string data;
            int inicio;
            int duracao;
            if (!lerTexto("Data da reserva (ex.: AAAA-MM-DD): ", data) ||
                !lerInteiro("Horario de inicio (0-23): ", 0, 23, inicio) ||
                !lerInteiro("Duracao em horas: ", 1, 24, duracao)) {
                break;
            }
            const int clienteId = sistema.getCliente(indiceCliente - 1)->getId();
            const int quadraId = sistema.getQuadra(indiceQuadra - 1)->getId();
            const int reservaId = sistema.criarReserva(clienteId, quadraId, data, inicio, duracao);
            if (reservaId < 0) {
                std::cout << "Nao foi possivel criar a reserva: " << sistema.getUltimoErro() << '\n';
            } else {
                std::cout << "Reserva criada. Valor total: "
                          << dinheiro(sistema.buscarReserva(reservaId)->getValorTotal()) << '\n';
                mostrarAviso(sistema);
            }
        } else if (opcao == 4) {
            std::cout << "\nClientes cadastrados:\n";
            if (sistema.getQtdClientes() == 0) {
                std::cout << "Nenhum cliente cadastrado.\n";
            }
            for (int i = 0; i < sistema.getQtdClientes(); ++i) {
                const Cliente* cliente = sistema.getCliente(i);
                std::cout << cliente->getId() << " - " << cliente->getNome()
                          << " (" << cliente->getEmail() << ")";
                if (cliente->getFaltas() > 0) {
                    std::cout << " | Faltas: " << cliente->getFaltas();
                }
                if (cliente->getDescontoProximaReserva() > 0) {
                    std::cout << " | Cupom: " << cliente->getDescontoProximaReserva() << "%";
                }
                if (cliente->estaBloqueado()) {
                    std::cout << " | BLOQUEADO";
                }
                std::cout << '\n';
            }

            std::cout << "\nQuadras cadastradas:\n";
            if (sistema.getQtdQuadras() == 0) {
                std::cout << "Nenhuma quadra cadastrada.\n";
            }
            for (int i = 0; i < sistema.getQtdQuadras(); ++i) {
                const Quadra* quadra = sistema.getQuadra(i);
                std::cout << quadra->getId() << " - " << quadra->getNome()
                          << " | Local: " << quadra->getLocalizacao()
                          << " | Preco/hora: " << dinheiro(quadra->getPrecoHora())
                          << " | Categoria: " << quadra->getCategoria()
                          << " | Estrategia: " << quadra->getEstrategia()->getNome()
                          << " | Politica: " << quadra->getPolitica()->getNome()
                          << " | Status: " << (quadra->isAtiva() ? "Ativa" : "Inativa")
                          << (sistema.quadraEmManutencao(quadra->getId())
                                  ? " | Em manutencao" : "")
                          << (sistema.quadraEmDestaque(quadra->getId())
                                  ? " | Em destaque" : "")
                          << " | Modalidades: " << quadra->tiposComoTexto() << '\n';
            }
        } else if (opcao == 9) {
            // Reservas concluidas que ainda nao foram avaliadas.
            std::vector<int> reservasIds;
            std::cout << "\nReservas concluidas sem avaliacao:\n";
            for (int i = 0; i < sistema.getQtdReservas(); ++i) {
                const Reserva* reserva = sistema.getReserva(i);
                if (reserva->getStatus() != StatusReserva::Concluida || reserva->foiAvaliada()) {
                    continue;
                }
                reservasIds.push_back(reserva->getId());
                std::cout << reservasIds.size()
                          << " - Cliente: " << reserva->getCliente()->getNome()
                          << " | Quadra: " << reserva->getQuadra()->getNome()
                          << " | Data: " << reserva->getDataReserva()
                          << " | Valor: " << dinheiro(reserva->getValorTotal()) << '\n';
            }
            if (reservasIds.empty()) {
                std::cout << "Nao ha reservas concluidas para avaliar.\n";
                continue;
            }

            int indiceReserva;
            int nota;
            std::string comentario;
            if (!lerInteiro("Numero da reserva: ", 1,
                            static_cast<int>(reservasIds.size()), indiceReserva) ||
                !lerInteiro("Nota (1-5): ", 1, 5, nota) ||
                !lerTexto("Comentario: ", comentario)) {
                break;
            }
            const int reservaId = reservasIds[indiceReserva - 1];
            const int avaliacaoId = sistema.avaliarReserva(reservaId, nota, comentario);
            if (avaliacaoId < 0) {
                std::cout << "A avaliacao nao pode ser registrada: "
                          << sistema.getUltimoErro() << '\n';
                continue;
            }
            const int quadraId = sistema.buscarReserva(reservaId)->getQuadra()->getId();
            std::cout << "Avaliacao registrada. Media da quadra: "
                      << std::fixed << std::setprecision(2)
                      << sistema.mediaDaQuadra(quadraId) << '\n';
            std::cout.unsetf(std::ios::floatfield);
            mostrarAviso(sistema);
        } else if (opcao == 10) {
            if (sistema.getQtdQuadras() == 0) {
                std::cout << "Cadastre uma quadra antes de registrar manutencao.\n";
                continue;
            }
            std::cout << "\nQuadras:\n";
            for (int i = 0; i < sistema.getQtdQuadras(); ++i) {
                const Quadra* quadra = sistema.getQuadra(i);
                std::cout << quadra->getId() << " - " << quadra->getNome() << '\n';
            }

            int quadraId;
            std::string dataInicio;
            std::string dataFim;
            std::string motivo;
            if (!lerInteiro("ID da quadra: ", 1, 1000000, quadraId) ||
                !lerTexto("Data inicial (AAAA-MM-DD): ", dataInicio) ||
                !lerTexto("Data final (AAAA-MM-DD): ", dataFim) ||
                !lerTexto("Motivo: ", motivo)) {
                break;
            }
            const int manutencaoId = sistema.registrarManutencao(
                quadraId, dataInicio, dataFim, motivo);
            if (manutencaoId < 0) {
                std::cout << "Manutencao nao registrada: " << sistema.getUltimoErro() << '\n';
            } else {
                std::cout << "Manutencao registrada com sucesso.\n";
                mostrarAviso(sistema);
            }
        } else if (opcao == 11) {
            std::vector<int> manutencoesAbertas;
            std::cout << "\nManutencoes abertas:\n";
            for (int i = 0; i < sistema.getQtdManutencoes(); ++i) {
                const Manutencao* manutencao = sistema.getManutencao(i);
                if (manutencao->estaAberta()) {
                    manutencoesAbertas.push_back(manutencao->getId());
                    std::cout << manutencoesAbertas.size() << " - Quadra "
                              << manutencao->getQuadraId() << " | "
                              << manutencao->getDataInicio() << " ate "
                              << manutencao->getDataFim() << " | "
                              << manutencao->getMotivo() << '\n';
                }
            }
            if (manutencoesAbertas.empty()) {
                std::cout << "Nao ha manutencoes abertas.\n";
                continue;
            }
            int indiceManutencao;
            if (!lerInteiro("Manutencao para encerrar: ", 1,
                            static_cast<int>(manutencoesAbertas.size()),
                            indiceManutencao)) {
                break;
            }
            if (sistema.encerrarManutencao(manutencoesAbertas[indiceManutencao - 1])) {
                std::cout << "Manutencao encerrada.\n";
            } else {
                mostrarErro(sistema);
            }
        } else if (opcao >= 5 && opcao <= 8) {
            // Lista as reservas ativas (confirmadas) e guarda os ids na ordem mostrada.
            std::vector<int> reservasIds;
            for (int i = 0; i < sistema.contarReservasAtivas(); ++i) {
                reservasIds.push_back(sistema.getReservaAtiva(i)->getId());
            }
            if (reservasIds.empty()) {
                std::cout << "Nao ha reservas ativas.\n";
                continue;
            }

            std::cout << "\nReservas ativas:\n";
            for (std::size_t i = 0; i < reservasIds.size(); ++i) {
                const Reserva* reserva = sistema.buscarReserva(reservasIds[i]);
                std::cout << i + 1 << " - Cliente: " << reserva->getCliente()->getNome()
                          << " | Quadra: " << reserva->getQuadra()->getNome()
                          << " | Data: " << reserva->getDataReserva()
                          << " | Inicio: " << reserva->getHorarioInicio() << "h"
                          << " | Duracao: " << reserva->getDuracaoHoras() << "h"
                          << " | Valor: " << dinheiro(reserva->getValorTotal()) << '\n';
            }

            if (opcao >= 6) {
                int indiceReserva;
                if (!lerInteiro("Numero da reserva: ", 1,
                                static_cast<int>(reservasIds.size()), indiceReserva)) {
                    break;
                }
                const int reservaId = reservasIds[indiceReserva - 1];
                if (opcao == 6) {
                    const double reembolso = sistema.cancelarReserva(reservaId);
                    if (reembolso < 0) {
                        std::cout << "A reserva nao pode ser cancelada: "
                                  << sistema.getUltimoErro() << '\n';
                    } else {
                        std::cout << "Reserva cancelada. Reembolso: " << dinheiro(reembolso) << '\n';
                        mostrarAviso(sistema);
                    }
                } else if (opcao == 7) {
                    if (sistema.concluirReserva(reservaId)) {
                        std::cout << "Reserva concluida.\n";
                    } else {
                        std::cout << "A reserva nao pode ser concluida: "
                                  << sistema.getUltimoErro() << '\n';
                    }
                } else if (sistema.registrarFalta(reservaId)) {
                    std::cout << "Falta registrada.\n";
                    mostrarAviso(sistema);
                } else {
                    std::cout << "A falta nao pode ser registrada: "
                              << sistema.getUltimoErro() << '\n';
                }
            }
        }
    }

    std::cout << "Encerrando o gerenciador de reservas.\n";
    return 0;
}