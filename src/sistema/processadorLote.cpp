#include "sistema/processadorLote.hpp"
#include "util/data.hpp"
#include "util/limitesEntrada.hpp"
#include "sistema/excecoes.hpp"

#include <fstream>
#include <stdexcept>
#include <string>
#include <cmath>
// Construtor da classe ProcessadorLote. Recebe uma referencia para o sistema de gestao.
ProcessadorLote::ProcessadorLote(SistemaGestao& sistema)
    : sistema_(sistema), qtdComandos_(0), qtdErros_(0), qtdConflitos_(0) {
    sistema_.cadastrarEspacosUFV();
}

std::string ProcessadorLote::getErro() const { return erro_; }
int ProcessadorLote::getQtdComandos() const { return qtdComandos_; }
int ProcessadorLote::getQtdErros() const { return qtdErros_; }

// ------------------------------------------------------------- apoio de texto ----
// Retira espacos, tabs e \r do inicio e do fim do texto.
std::string ProcessadorLote::limpar(const std::string& texto) {
    int inicio = 0;
    int fim = static_cast<int>(texto.size());
    while (inicio < fim && (texto[inicio] == ' ' || texto[inicio] == '\t' || texto[inicio] == '\r')) {
        inicio++;
    }
    while (fim > inicio && (texto[fim - 1] == ' ' || texto[fim - 1] == '\t' || texto[fim - 1] == '\r')) {
        fim--;
    }
    return texto.substr(inicio, fim - inicio);
}
// Converte o texto para maiusculas (nao mexe nos outros caracteres).
std::string ProcessadorLote::maiusculas(const std::string& texto) {
    std::string r = texto;
    for (std::string::size_type i = 0; i < r.size(); i++) {
        if (r[i] >= 'a' && r[i] <= 'z') {
            r[i] = static_cast<char>(r[i] - 'a' + 'A');
        }
    }
    return r;
}

// Separa o texto pelo separador (campos ja sem espacos nas pontas). Devolve a quantidade.
// O ultimo campo guarda o resto da linha, assim um comentario pode ter ";".
int ProcessadorLote::dividir(const std::string& texto, char separador, std::string campos[],
                             int maximo) {
    int qtd = 0;
    std::string::size_type inicio = 0;
    while (qtd < maximo - 1) {
        std::string::size_type pos = texto.find(separador, inicio);
        if (pos == std::string::npos) {
            break;
        }
        campos[qtd] = limpar(texto.substr(inicio, pos - inicio));
        qtd++;
        inicio = pos + 1;
    }
    campos[qtd] = limpar(texto.substr(inicio));
    qtd++;
    return qtd;
}
//
bool ProcessadorLote::lerInteiro(const std::string& texto, int& valor) {
    try {
        std::string::size_type usados = 0;
        int v = std::stoi(texto, &usados);
        if (usados != texto.size()) {
            return false;
        }
        valor = v;
        return true;
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::out_of_range&) {
        return false;
    }
}

bool ProcessadorLote::lerDecimal(const std::string& texto, double& valor) {
    // aceita "80,5" ou "80.5"
    std::string t = texto;
    for (std::string::size_type i = 0; i < t.size(); i++) {
        if (t[i] == ',') {
            t[i] = '.';
        }
    }
    try {
        std::string::size_type usados = 0;
        double v = std::stod(t, &usados);
        if (usados != t.size()) {
            return false;
        }
        valor = v;
        return true;
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::out_of_range&) {
        return false;
    }
}

bool ProcessadorLote::lerCategoria(const std::string& texto, Categoria& categoria) {
    std::string t = maiusculas(texto);
    if (t == "SIMPLES") categoria = Categoria::Simples;
    else if (t == "COBERTA") categoria = Categoria::Coberta;
    else if (t == "ILUMINADA") categoria = Categoria::Iluminada;
    else if (t == "PREMIUM") categoria = Categoria::Premium;
    else return false;
    return true;
}

bool ProcessadorLote::lerPolitica(const std::string& texto, TipoPolitica& politica) {
    std::string t = maiusculas(texto);
    if (t == "FLEXIVEL") politica = TipoPolitica::Flexivel;
    else if (t == "MODERADA") politica = TipoPolitica::Moderada;
    else if (t == "RIGIDA") politica = TipoPolitica::Rigida;
    else return false;
    return true;
}

bool ProcessadorLote::lerEstrategia(const std::string& texto, TipoEstrategia& estrategia) {
    std::string t = maiusculas(texto);
    if (t == "PADRAO") estrategia = TipoEstrategia::Padrao;
    else if (t == "MENSALISTA") estrategia = TipoEstrategia::Mensalista;
    else if (t == "PICO") estrategia = TipoEstrategia::Pico;
    else return false;
    return true;
}

bool ProcessadorLote::lerModalidade(const std::string& texto, TipoQuadra& tipo) {
    std::string t = maiusculas(texto);
    if (t == "FUTEBOL") tipo = TipoQuadra::Futebol;
    else if (t == "BASQUETE") tipo = TipoQuadra::Basquete;
    else if (t == "VOLEI") tipo = TipoQuadra::Volei;
    else if (t == "TENIS") tipo = TipoQuadra::Tenis;
    else if (t == "BEACHTENNIS") tipo = TipoQuadra::BeachTennis;
    else if (t == "PADEL") tipo = TipoQuadra::Padel;
    else if (t == "HANDEBOL") tipo = TipoQuadra::Handebol;
    else if (t == "ATLETISMO") tipo = TipoQuadra::Atletismo;
    else if (t == "NATACAO" || t == "NATAÇÃO") tipo = TipoQuadra::Natacao;
    else if (t == "FUTSAL") tipo = TipoQuadra::Futsal;
    else if (t == "FUTEBOLSOCIETY" || t == "FUTEBOL SOCIETY") tipo = TipoQuadra::FutebolSociety;
    else return false;
    return true;
}

// 12.5 -> "12,50"
std::string ProcessadorLote::decimal(double valor) {
    long centavos = static_cast<long>(valor * 100.0 + 0.5);
    long reais = centavos / 100;
    long resto = centavos % 100;
    std::string r = std::to_string(reais) + ",";
    if (resto < 10) {
        r += "0";
    }
    return r + std::to_string(resto);
}

std::string ProcessadorLote::dinheiro(double valor) { return "R$ " + decimal(valor); }

// ------------------------------------------------------------------- comandos ----
// Executa uma linha. Devolve true se deu certo; "resultado" recebe o texto do log.
bool ProcessadorLote::executarComando(const std::string& linha, std::string& resultado) {
    // Cada linha comeca sem mensagens residuais do comando anterior.
    sistema_.limparMensagens();
    const int MAX_CAMPOS = 8;
    std::string c[MAX_CAMPOS];
    int n = dividir(linha, ';', c, MAX_CAMPOS);
    std::string comando = maiusculas(c[0]);
    int id = 0;
    bool ok = true;
    // Comandos de cadastro e configuracao do sistema
    if (comando == "DATA") {
        if (n < 2) { resultado = "Uso: DATA;DD/MM/AAAA"; return false; }
        const std::string dataISO = Data::paraISO(c[1]);
        ok = !dataISO.empty() && sistema_.definirDataHoje(dataISO);
        resultado = ok ? "Data de hoje: " + Data::paraBR(dataISO) :
                 (dataISO.empty() ? "Data invalida. Use DD/MM/AAAA." : sistema_.getUltimoErro());
    } else if (comando == "HORA") {
        int hora = 0;
        if (n < 2 || !lerInteiro(c[1], hora)) { resultado = "Uso: HORA;0-23"; return false; }
        ok = sistema_.definirHoraAgora(hora);
        resultado = ok ? "Hora de agora: " + std::to_string(hora) + "h" : sistema_.getUltimoErro();
    } else if (comando == "CLIENTE") {
        if (n < 3) { resultado = "Uso: CLIENTE;nome;email"; return false; }
        id = sistema_.cadastrarCliente(c[1], c[2]);
        ok = id >= 0;
        resultado = ok ? "Cliente cadastrado (id=" + std::to_string(id) + ")" : sistema_.getUltimoErro();
    } else if (comando == "QUADRA") {
        // QUADRA;nome;local;precoHora;categoria;modalidade1,modalidade2;politica(opcional)
        double preco = 0;
        Categoria categoria = Categoria::Simples;
        TipoPolitica politica = TipoPolitica::Flexivel;
        if (n < 6 || !lerDecimal(c[3], preco) || !lerCategoria(c[4], categoria)) {
            resultado = "Uso: QUADRA;nome;local;precoHora;categoria;modalidades;politica";
            return false;
        }
        if (n >= 7 && !lerPolitica(c[6], politica)) {
            resultado = "Politica desconhecida: " + c[6];
            return false;
        }
        std::string nomes[Quadra::MAX_TIPOS];
        TipoQuadra tipos[Quadra::MAX_TIPOS];
        int qtdTipos = dividir(c[5], ',', nomes, Quadra::MAX_TIPOS);
        for (int i = 0; i < qtdTipos; i++) {
            if (!lerModalidade(nomes[i], tipos[i])) {
                resultado = "Modalidade desconhecida: " + nomes[i];
                return false;
            }
        }
        id = sistema_.cadastrarQuadra(c[1], c[2], preco, categoria, tipos, qtdTipos, politica);
        ok = id >= 0;
        resultado = ok ? "Quadra cadastrada (id=" + std::to_string(id) + ")" : sistema_.getUltimoErro();
    } else if (comando == "PRECO") {
        double preco = 0;
        if (n < 3 || !lerInteiro(c[1], id) || !lerDecimal(c[2], preco)) {
            resultado = "Uso: PRECO;idQuadra;precoHora"; return false;
        }
        ok = sistema_.definirPrecoQuadra(id, preco);
        resultado = ok ? "Preco da quadra atualizado" : sistema_.getUltimoErro();
    } else if (comando == "EDITAR_QUADRA") {
        double preco = 0;
        if (n < 5 || !lerInteiro(c[1], id) || !lerDecimal(c[4], preco)) {
            resultado = "Uso: EDITAR_QUADRA;idQuadra;nome;localizacao;precoHora"; return false;
        }
        ok = sistema_.editarQuadra(id, c[2], c[3], preco);
        resultado = ok ? "Quadra editada" : sistema_.getUltimoErro();
    } else if (comando == "EXCLUIR_QUADRA") {
        if (n < 2 || !lerInteiro(c[1], id)) { resultado = "Uso: EXCLUIR_QUADRA;idQuadra"; return false; }
        ok = sistema_.excluirQuadra(id);
        resultado = ok ? "Quadra excluida" : sistema_.getUltimoErro();
    } else if (comando == "AVALIAR_QUADRA") {
        int cliente = 0, nota = 0;
        if (n < 4 || !lerInteiro(c[1], cliente) || !lerInteiro(c[2], id) || !lerInteiro(c[3], nota)) {
            resultado = "Uso: AVALIAR_QUADRA;idCliente;idQuadra;nota;comentario"; return false;
        }
        std::string comentario = (n >= 5) ? c[4] : "";
        int avaliacao = sistema_.avaliarQuadra(cliente, id, nota, comentario);
        ok = avaliacao >= 0;
        resultado = ok ? "Avaliacao da quadra registrada (id=" + std::to_string(avaliacao) + ")" : sistema_.getUltimoErro();
    } else if (comando == "DISPONIVEL") {
        int hora = 0, duracao = 1;
        if (n < 5 || !lerInteiro(c[1], id) || !lerInteiro(c[3], hora) ||
            (n >= 5 && !lerInteiro(c[4], duracao))) {
            resultado = "Uso: DISPONIVEL;idQuadra;data;hora;duracao"; return false;
        }
        const Quadra* q = sistema_.buscarQuadra(id);
        if (q == nullptr) { resultado = "Quadra nao encontrada"; return false; }
        const std::string dataISO = Data::paraISO(c[2]);
        ok = !dataISO.empty() && sistema_.verificarDisponibilidade(*q, dataISO, hora, duracao);
        resultado = ok ? "Horario disponivel" : "Horario indisponivel ou dados invalidos";
    } else if (comando == "ESTRATEGIA") {
        TipoEstrategia tipo = TipoEstrategia::Padrao;
        if (n < 3 || !lerInteiro(c[1], id) || !lerEstrategia(c[2], tipo)) {
            resultado = "Uso: ESTRATEGIA;idQuadra;PADRAO|MENSALISTA|PICO";
            return false;
        }
        ok = sistema_.definirEstrategiaQuadra(id, tipo);
        resultado = ok ? "Estrategia da quadra " + c[1] + ": " + maiusculas(c[2]) : sistema_.getUltimoErro();
    } else if (comando == "ATIVAR") {
        if (n < 2 || !lerInteiro(c[1], id)) { resultado = "Uso: ATIVAR;idQuadra"; return false; }
        ok = sistema_.alternarAtivaQuadra(id);
        const Quadra* q = sistema_.buscarQuadra(id);
        if (ok && q != nullptr) {
            resultado = q->isAtiva() ? "Quadra ativada" : "Quadra desativada";
        } else {
            resultado = sistema_.getUltimoErro();
        }
    } else if (comando == "DESBLOQUEAR") {
        if (n < 2 || !lerInteiro(c[1], id)) { resultado = "Uso: DESBLOQUEAR;idCliente"; return false; }
        ok = sistema_.desbloquearCliente(id);
        resultado = ok ? "Cliente desbloqueado" : sistema_.getUltimoErro();
    } else if (comando == "RESERVA") {
        // RESERVA;idCliente;idQuadra;data;hora;duracao(opcional, padrao 1)
        int cliente = 0, quadra = 0, hora = 0, duracao = 1;
        if (n < 5 || !lerInteiro(c[1], cliente) || !lerInteiro(c[2], quadra) ||
            !lerInteiro(c[4], hora) || (n >= 6 && !lerInteiro(c[5], duracao))) {
            resultado = "Uso: RESERVA;idCliente;idQuadra;data;hora;duracao";
            return false;
        }
        const std::string dataISO = Data::paraISO(c[3]);
        id = dataISO.empty() ? -1 : sistema_.criarReserva(cliente, quadra, dataISO, hora, duracao);
        ok = id >= 0;
        if (ok) {
            const Reserva* r = sistema_.buscarReserva(id);
            resultado = "Reserva confirmada (id=" + std::to_string(id) + ")";
            if (r != nullptr) {
                resultado += ", valor " + dinheiro(r->getValorTotal());
            }
        } else {
            resultado = sistema_.getUltimoErro();
            if (resultado.find("reserva nesse horário") != std::string::npos ||
                resultado.find("manutenção") != std::string::npos) {
                qtdConflitos_++;
            }
        }
    } else if (comando == "CANCELAR") {
        if (n < 2 || !lerInteiro(c[1], id)) { resultado = "Uso: CANCELAR;idReserva"; return false; }
        double reembolso = sistema_.cancelarReserva(id);
        ok = reembolso >= 0;
        resultado = ok ? "Reserva cancelada, reembolso " + dinheiro(reembolso) : sistema_.getUltimoErro();
    } else if (comando == "CONCLUIR") {
        if (n < 2 || !lerInteiro(c[1], id)) { resultado = "Uso: CONCLUIR;idReserva"; return false; }
        ok = sistema_.concluirReserva(id);
        resultado = ok ? "Reserva concluida" : sistema_.getUltimoErro();
    } else if (comando == "FALTA") {
        if (n < 2 || !lerInteiro(c[1], id)) { resultado = "Uso: FALTA;idReserva"; return false; }
        ok = sistema_.registrarFalta(id);
        resultado = ok ? "Falta registrada" : sistema_.getUltimoErro();
    } else if (comando == "AVALIAR") {
        int nota = 0;
        if (n < 3 || !lerInteiro(c[1], id) || !lerInteiro(c[2], nota)) {
            resultado = "Uso: AVALIAR;idReserva;nota;comentario";
            return false;
        }
        std::string comentario = (n >= 4) ? c[3] : "";
        int avaliacao = sistema_.avaliarReserva(id, nota, comentario);
        ok = avaliacao >= 0;
        resultado = ok ? "Avaliacao registrada (id=" + std::to_string(avaliacao) + ")" : sistema_.getUltimoErro();
    } else if (comando == "MANUTENCAO") {
        if (n < 4 || !lerInteiro(c[1], id)) {
            resultado = "Uso: MANUTENCAO;idQuadra;dataInicio;dataFim;motivo";
            return false;
        }
        std::string motivo = (n >= 5) ? c[4] : "";
        const std::string inicioISO = Data::paraISO(c[2]);
        const std::string fimISO = Data::paraISO(c[3]);
        if (inicioISO.empty() || fimISO.empty()) {
            resultado = "Datas invalidas. Use DD/MM/AAAA.";
            return false;
        }
        int manutencao = sistema_.registrarManutencao(id, inicioISO, fimISO, motivo);
        ok = manutencao >= 0;
        resultado = ok ? "Manutencao registrada (id=" + std::to_string(manutencao) + ")" : sistema_.getUltimoErro();
    } else if (comando == "ENCERRAR_MANUTENCAO") {
        if (n < 2 || !lerInteiro(c[1], id)) { resultado = "Uso: ENCERRAR_MANUTENCAO;idManutencao"; return false; }
        ok = sistema_.encerrarManutencao(id);
        resultado = ok ? "Manutencao encerrada" : sistema_.getUltimoErro();
    } else {
        resultado = "Comando desconhecido: " + c[0];
        return false;
    }

    // Efeitos em outras classes (cupom, reservas canceladas por manutencao...).
    // DATA e HORA nao geram aviso (o ultimo aviso guardado seria de outro comando).
    bool geraAviso = (comando != "DATA" && comando != "HORA");
    if (ok && geraAviso && !sistema_.getUltimoAviso().empty()) {
        resultado += " | " + sistema_.getUltimoAviso();
    }
    return ok;
}

// ------------------------------------------------------------------ processar ----

bool ProcessadorLote::processar(const std::string& arquivoEntrada, const std::string& arquivoSaida) {
    std::ifstream entrada(arquivoEntrada.c_str());
    if (!entrada.is_open()) {
        erro_ = "Nao foi possivel abrir o arquivo de entrada: " + arquivoEntrada;
        return false;
    }

    qtdComandos_ = 0;
    qtdErros_ = 0;
    qtdConflitos_ = 0;
    erro_.clear();

    // O relogio comeca indisponivel para o lote, mesmo que Relogio tenha
    // valores internos padrao. DATA e HORA validas liberam as operacoes dependentes.
    bool dataDisponivel = false;
    bool horaDisponivel = false;

    const auto dataNoFormatoBR = [](const std::string& valor) -> bool {
        if (valor.size() != 10 || valor[2] != '/' || valor[5] != '/') return false;
        for (std::string::size_type i = 0; i < valor.size(); ++i) {
            if (i == 2 || i == 5) continue;
            if (valor[i] < '0' || valor[i] > '9') return false;
        }
        return !Data::paraISO(valor).empty();
    };

    std::string saida = "=== LOG DA SIMULACAO EM LOTE ===\nEntrada: " + arquivoEntrada + "\n\n";
    std::string linha;
    int numeroLinha = 0;

    while (std::getline(entrada, linha)) {
        ++numeroLinha;
        linha = limpar(linha);
        if (linha.empty() || linha[0] == '#') continue;

        std::string resultado;
        bool ok = false;
        bool estruturaValida = true;
        const bool linhaExcessiva = linha.size() > LimitesEntrada::LINHA_LOTE;
        const int MAX_CAMPOS = 8;
        std::string c[MAX_CAMPOS];
        int n = dividir(linha, ';', c, MAX_CAMPOS);
        const std::string comando = maiusculas(c[0]);

        // Se DATA/HORA forem escritas incorretamente, invalidamos o estado
        // correspondente. Uma nova linha valida pode recupera-lo mais adiante.
        if (comando == "DATA" && linha.find(';') == std::string::npos) dataDisponivel = false;
        if (comando == "HORA" && linha.find(';') == std::string::npos) horaDisponivel = false;

        if (linhaExcessiva) {
            estruturaValida = false;
            resultado = "Linha excede o limite de " +
                        std::to_string(LimitesEntrada::LINHA_LOTE) + " caracteres.";
        } else if (c[0].empty()) {
            estruturaValida = false;
            resultado = "Nome do comando vazio.";
        } else if (linha.find(';') == std::string::npos) {
            estruturaValida = false;
            resultado = "Separador ';' ausente no comando " + comando + ".";
        } else {
            int minimo = 0;
            int maximo = 0;
            if (comando == "DATA" || comando == "HORA" || comando == "EXCLUIR_QUADRA" ||
                comando == "DESBLOQUEAR" || comando == "ATIVAR" || comando == "CANCELAR" ||
                comando == "CONCLUIR" || comando == "FALTA" || comando == "ENCERRAR_MANUTENCAO") {
                minimo = maximo = 2;
            } else if (comando == "CLIENTE") {
                minimo = maximo = 3;
            } else if (comando == "QUADRA") {
                minimo = 6; maximo = 7;
            } else if (comando == "DISPONIVEL") {
                minimo = maximo = 5;
            } else if (comando == "RESERVA") {
                minimo = 5; maximo = 6;
            } else if (comando == "PRECO" || comando == "ESTRATEGIA") {
                minimo = maximo = 3;
            } else if (comando == "EDITAR_QUADRA") {
                minimo = maximo = 5;
            } else if (comando == "AVALIAR") {
                minimo = 3; maximo = 4;
            } else if (comando == "AVALIAR_QUADRA") {
                minimo = 4; maximo = 5;
            } else if (comando == "MANUTENCAO") {
                minimo = 4; maximo = 5;
            } else {
                estruturaValida = false;
                resultado = "Comando desconhecido: " + c[0] + ".";
            }

            if (estruturaValida && (n < minimo || n > maximo)) {
                estruturaValida = false;
                resultado = "Quantidade incorreta de campos para " + comando + ". Esperado: " +
                    std::to_string(minimo) + (minimo == maximo ? " campo(s)." :
                    " a " + std::to_string(maximo) + " campos.");
            }

            if (estruturaValida) {
                int obrigatorios = n;
                if (comando == "AVALIAR" || comando == "AVALIAR_QUADRA" || comando == "MANUTENCAO") obrigatorios = minimo;
                if (comando == "QUADRA" && n == 7) obrigatorios = 6;
                if (comando == "RESERVA" && n == 6) obrigatorios = 6;

                for (int i = 1; i < obrigatorios; ++i) {
                    if (c[i].empty()) {
                        estruturaValida = false;
                        resultado = "Campo " + std::to_string(i + 1) + " vazio no comando " + comando + ".";
                        break;
                    }
                }
            }

            if (estruturaValida) {
                int inteiro = 0;
                double decimalValor = 0.0;
                const auto exigeInteiro = [&](int indice) {
                    if (indice >= n || !lerInteiro(c[indice], inteiro)) {
                        estruturaValida = false;
                        resultado = "Campo " + std::to_string(indice + 1) +
                                    " deve ser um numero inteiro em " + comando + ".";
                    }
                };
                const auto exigeDecimal = [&](int indice) {
                    if (indice >= n || !lerDecimal(c[indice], decimalValor) || !std::isfinite(decimalValor)) {
                        estruturaValida = false;
                        resultado = "Campo " + std::to_string(indice + 1) +
                                    " deve ser numerico em " + comando + ".";
                    }
                };

                if (comando == "DATA") {
                    if (!dataNoFormatoBR(c[1])) {
                        estruturaValida = false;
                        resultado = "DATA invalida. Use uma data real no formato DD/MM/AAAA.";
                        dataDisponivel = false;
                    }
                } else if (comando == "HORA") {
                    exigeInteiro(1);
                    if (estruturaValida) {
                        int hora = 0;
                        lerInteiro(c[1], hora);
                        if (hora < 0 || hora > 23) {
                            estruturaValida = false;
                            resultado = "HORA invalida. Informe um valor entre 0 e 23.";
                        }
                    }
                    if (!estruturaValida) horaDisponivel = false;
                } else if (comando == "CLIENTE") {
                    // Nome e e-mail sao texto livre, mas nao podem estar vazios.
                } else if (comando == "QUADRA") {
                    exigeDecimal(3);
                    Categoria categoria = Categoria::Simples;
                    if (estruturaValida && !lerCategoria(c[4], categoria)) {
                        estruturaValida = false; resultado = "Categoria desconhecida em QUADRA.";
                    }
                    if (estruturaValida && n >= 7) {
                        TipoPolitica politica = TipoPolitica::Flexivel;
                        if (!lerPolitica(c[6], politica)) {
                            estruturaValida = false; resultado = "Politica desconhecida em QUADRA.";
                        }
                    }
                    if (estruturaValida) {
                        std::string nomes[Quadra::MAX_TIPOS];
                        TipoQuadra tipos[Quadra::MAX_TIPOS];
                        const int qtd = dividir(c[5], ',', nomes, Quadra::MAX_TIPOS);
                        for (int i = 0; i < qtd; ++i) {
                            if (nomes[i].empty() || !lerModalidade(nomes[i], tipos[i])) {
                                estruturaValida = false;
                                resultado = "Modalidade vazia ou desconhecida em QUADRA.";
                                break;
                            }
                        }
                    }
                } else if (comando == "DISPONIVEL") {
                    exigeInteiro(1); if (estruturaValida) exigeInteiro(3); if (estruturaValida) exigeInteiro(4);
                    if (estruturaValida && !dataNoFormatoBR(c[2])) {
                        estruturaValida = false; resultado = "Data invalida em DISPONIVEL; use DD/MM/AAAA.";
                    }
                } else if (comando == "RESERVA") {
                    exigeInteiro(1); if (estruturaValida) exigeInteiro(2); if (estruturaValida) exigeInteiro(4);
                    if (estruturaValida && n >= 6) exigeInteiro(5);
                    if (estruturaValida && !dataNoFormatoBR(c[3])) {
                        estruturaValida = false; resultado = "Data invalida em RESERVA; use DD/MM/AAAA.";
                    }
                } else if (comando == "PRECO") {
                    exigeInteiro(1); if (estruturaValida) exigeDecimal(2);
                } else if (comando == "ESTRATEGIA") {
                    exigeInteiro(1);
                    TipoEstrategia estrategia = TipoEstrategia::Padrao;
                    if (estruturaValida && !lerEstrategia(c[2], estrategia)) {
                        estruturaValida = false; resultado = "Estrategia desconhecida.";
                    }
                } else if (comando == "EDITAR_QUADRA") {
                    exigeInteiro(1); if (estruturaValida) exigeDecimal(4);
                } else if (comando == "EXCLUIR_QUADRA" || comando == "DESBLOQUEAR" || comando == "ATIVAR" ||
                           comando == "CANCELAR" || comando == "CONCLUIR" || comando == "FALTA" ||
                           comando == "ENCERRAR_MANUTENCAO") {
                    exigeInteiro(1);
                } else if (comando == "AVALIAR") {
                    exigeInteiro(1); if (estruturaValida) exigeInteiro(2);
                } else if (comando == "AVALIAR_QUADRA") {
                    exigeInteiro(1); if (estruturaValida) exigeInteiro(2); if (estruturaValida) exigeInteiro(3);
                } else if (comando == "MANUTENCAO") {
                    exigeInteiro(1);
                    if (estruturaValida && (!dataNoFormatoBR(c[2]) || !dataNoFormatoBR(c[3]))) {
                        estruturaValida = false; resultado = "Datas invalidas em MANUTENCAO; use DD/MM/AAAA.";
                    }
                }
            }
        }

        // Uma linha com erro estrutural e registrada, mas nao interrompe a semana.
        // Se for uma atualizacao de relogio, o respectivo estado fica indisponivel.
        if (!estruturaValida) {
            if (comando == "DATA") dataDisponivel = false;
            if (comando == "HORA") horaDisponivel = false;
            ok = false;
        } else {
            const bool precisaDataHora = (comando == "DISPONIVEL" || comando == "RESERVA" ||
                                          comando == "CONCLUIR" || comando == "FALTA");
            const bool precisaData = (comando == "CANCELAR");

            if (precisaDataHora && (!dataDisponivel || !horaDisponivel)) {
                ok = false;
                resultado = "Operacao bloqueada: ";
                if (!dataDisponivel && !horaDisponivel) resultado += "DATA e HORA ainda nao estao validas.";
                else if (!dataDisponivel) resultado += "DATA ainda nao esta valida.";
                else resultado += "HORA ainda nao esta valida.";
            } else if (precisaData && !dataDisponivel) {
                ok = false;
                resultado = "Operacao bloqueada: DATA ainda nao esta valida.";
            } else {
                try {
                    ok = executarComando(linha, resultado);
                } catch (const ErroSistema& erro) {
                    resultado = erro.what();
                    ok = false;
                } catch (const std::exception& erro) {
                    resultado = std::string("Falha inesperada ao executar comando: ") + erro.what();
                    ok = false;
                } catch (...) {
                    resultado = "Falha inesperada de origem desconhecida ao executar comando.";
                    ok = false;
                }

                // Somente uma atualizacao realmente aceita pelo sistema recupera o relogio.
                if (comando == "DATA") dataDisponivel = ok;
                if (comando == "HORA") horaDisponivel = ok;
            }
        }

        ++qtdComandos_;
        if (!ok) ++qtdErros_;
        saida += "[linha " + std::to_string(numeroLinha) + "] " + linha + "\n";
        saida += std::string(ok ? "    OK:   " : "    ERRO: ") + resultado + "\n";
    }
    entrada.close();

    saida += "\n--- ESTADO FINAL DO RELOGIO ---\n";
    saida += std::string("DATA: ") + (dataDisponivel ? "valida" : "indisponivel") + "\n";
    saida += std::string("HORA: ") + (horaDisponivel ? "valida" : "indisponivel") + "\n";
    saida += "\n" + gerarRelatorio();

    std::ofstream arquivo(arquivoSaida.c_str());
    if (!arquivo.is_open()) {
        erro_ = "Nao foi possivel gravar o arquivo de saida: " + arquivoSaida;
        return false;
    }
    arquivo << saida;
    arquivo.close();
    return true;
}

// ------------------------------------------------------------------ relatorio ----

std::string ProcessadorLote::gerarRelatorio() const {
    std::string r = "=== RELATORIO FINAL ===\n";
    r += "Comandos executados: " + std::to_string(qtdComandos_) + "\n";
    r += "Comandos com erro:   " + std::to_string(qtdErros_) + "\n";
    r += "Conflitos (horario ocupado ou quadra em manutencao): " + std::to_string(qtdConflitos_) + "\n";
    r += "Data de hoje no sistema: " + Data::paraBR(sistema_.getDataHoje()) + "\n";
    r += "Clientes cadastrados: " + std::to_string(sistema_.getQtdClientes()) + "\n";
    r += "Espacos cadastrados: " + std::to_string(sistema_.getQtdQuadras()) + "\n";
    r += "Reservas no historico: " + std::to_string(sistema_.getQtdReservas()) + "\n";
    r += "Avaliacoes registradas: " + std::to_string(sistema_.getQtdAvaliacoes()) + "\n";
    r += "Manutencoes registradas: " + std::to_string(sistema_.getQtdManutencoes()) + "\n";

    r += "\n--- Ocupacao por quadra ---\n";
    if (sistema_.getQtdQuadras() == 0) {
        r += "(nenhuma quadra cadastrada)\n";
    }
    for (int i = 0; i < sistema_.getQtdQuadras(); i++) {
        const Quadra* q = sistema_.getQuadra(i);
        int confirmadas = 0, concluidas = 0, canceladas = 0, faltas = 0, horas = 0;
        double receita = 0;
        for (int j = 0; j < sistema_.getQtdReservas(); j++) {
            const Reserva* res = sistema_.getReserva(j);
            if (res->getQuadraId() != q->getId()) {
                continue;
            }
            switch (res->getStatus()) {
                case StatusReserva::Confirmada: confirmadas++; horas += res->getDuracaoHoras(); break;
                case StatusReserva::Concluida:
                    concluidas++;
                    horas += res->getDuracaoHoras();
                    receita += res->getValorTotal();
                    break;
                case StatusReserva::Cancelada: canceladas++; break;
                case StatusReserva::Falta: faltas++; break;
            }
        }
        std::string situacao = q->isAtiva() ? "ativa" : "inativa";
        if (sistema_.quadraEmManutencao(q->getId())) {
            situacao += ", em manutencao";
        }
        r += "Quadra " + std::to_string(q->getId()) + " - " + q->getNome() + " (" + q->getCategoria() +
             ", " + q->getEstrategia()->getNome() + ", " + q->getPolitica()->getNome() + ", " + situacao + ")\n";
        r += "    reservas: " + std::to_string(confirmadas) + " confirmadas, " + std::to_string(concluidas) +
             " concluidas, " + std::to_string(canceladas) + " canceladas, " + std::to_string(faltas) + " faltas\n";
        r += "    horas reservadas: " + std::to_string(horas) + "h | receita das concluidas: " + dinheiro(receita) + "\n";
        int qtdAval = sistema_.contarAvaliacoesDaQuadra(q->getId());
        if (qtdAval > 0) {
            r += "    avaliacao media: " + decimal(sistema_.mediaDaQuadra(q->getId())) + " (" +
                 std::to_string(qtdAval) + " avaliacoes)";
            r += sistema_.quadraEmDestaque(q->getId()) ? " - EM DESTAQUE\n" : "\n";
        } else {
            r += "    sem avaliacoes\n";
        }
    }

    r += "\n--- Clientes ---\n";
    if (sistema_.getQtdClientes() == 0) {
        r += "(nenhum cliente cadastrado)\n";
    }
    for (int i = 0; i < sistema_.getQtdClientes(); i++) {
        const Cliente* c = sistema_.getCliente(i);
        r += "Cliente " + std::to_string(c->getId()) + " - " + c->getNome() + ": " +
             std::to_string(c->getQtdReservas()) + " reservas, " + std::to_string(c->getFaltas()) + " faltas";
        if (c->estaBloqueado()) {
            r += " (BLOQUEADO)";
        }
        if (c->getDescontoProximaReserva() > 0) {
            r += " (cupom de " + std::to_string(c->getDescontoProximaReserva()) + "%)";
        }
        r += "\n";
    }
    return r;
}
