#include "modelos/quadra.hpp"
#include <stdexcept>
#include "estrategias/estrategiaPadrao.hpp"
#include "util/geradorId.hpp"

// Valores usados no calculo (so existem neste arquivo).
const double ADICIONAL_NOTURNO_POR_HORA = 10.0;
const int INICIO_DA_NOITE = 18;

// Quantas horas da reserva caem a partir das 18h.
static int horasNoturnas(int horarioInicio, int duracao) {
    int quantidade = 0;
    for (int hora = horarioInicio; hora < horarioInicio + duracao; hora++) {
        if (hora >= INICIO_DA_NOITE) {
            quantidade++;
        }
    }
    return quantidade;
}
// Converte o tipo de quadra para string.
std::string nomeTipoQuadra(TipoQuadra tipo) {
    switch (tipo) {
        case TipoQuadra::Futebol:     return "Futebol";
        case TipoQuadra::Basquete:    return "Basquete";
        case TipoQuadra::Volei:       return "Vôlei";
        case TipoQuadra::Tenis:       return "Tênis";
        case TipoQuadra::BeachTennis: return "Beach tennis";
        case TipoQuadra::Padel:       return "Padel";
        case TipoQuadra::Handebol:    return "Handebol";
        case TipoQuadra::Atletismo:   return "Atletismo";
        case TipoQuadra::Natacao:     return "Natação";
        case TipoQuadra::Futsal:      return "Futsal";
        case TipoQuadra::FutebolSociety: return "Futebol society";
    }
    return "Desconhecida";
}

// ----- Quadra ---------------------------------------------------------------
Quadra::Quadra(const std::string& nome, const std::string& localizacao, const TipoQuadra tipos[],
               int qtdTipos, double precoHora, TipoPolitica tipoPolitica,
               std::unique_ptr<EstrategiaPreco> estrategia)
    : estrategia_(estrategia ? std::move(estrategia) : std::make_unique<EstrategiaPadrao>()),
      politica_(criarPolitica(tipoPolitica)) {
    id_ = proximoId<Quadra>();
    nome_ = nome;
    localizacao_ = localizacao;
    precoHora_ = precoHora;
    ativa_ = true;
    reclamacoes_ = 0;
    qtdTipos_ = 0;
    for (int i = 0; i < qtdTipos && i < MAX_TIPOS; i++) {
        tipos_[i] = tipos[i];
        qtdTipos_++;
    }
}

Quadra::~Quadra() = default;
// A versao sem horario e so uma estimativa de dia: usa o preco/hora (e o adicional
double Quadra::calcularValorReserva(int duracao) const {
    return precoHora_ * duracao;
}

// A estrategia de preco calcula o valor base; as subclasses somam os adicionais.
double Quadra::calcularValorReserva(int duracao, int horarioInicio) const {
    return estrategia_->calcularPreco(precoHora_, duracao, horarioInicio);
}

std::string Quadra::getCategoria() const {
    return "Simples (descoberta, sem iluminação)";
}

int Quadra::getId() const {
    return id_;
}

std::string Quadra::getNome() const {
    return nome_;
}

std::string Quadra::getLocalizacao() const {
    return localizacao_;
}

void Quadra::setNome(const std::string& nome) {
    nome_ = nome;
}

void Quadra::setLocalizacao(const std::string& localizacao) {
    localizacao_ = localizacao;
}

int Quadra::getQtdTipos() const {
    return qtdTipos_;
}
// Retorna o tipo da quadra no indice informado. Lanca std::out_of_range se o indice for invalido.
TipoQuadra Quadra::getTipo(int indice) const {
    if (indice < 0 || indice >= qtdTipos_) {
        throw std::out_of_range("Quadra::getTipo: indice invalido");
    }
    return tipos_[indice];
}
// Retorna uma string com os tipos da quadra separados por vírgula.
std::string Quadra::tiposComoTexto() const {
    std::string texto = "";
    for (int i = 0; i < qtdTipos_; i++) {
        if (i > 0) {
            texto += ", ";
        }
        texto += nomeTipoQuadra(tipos_[i]);
    }
    return texto;
}

double Quadra::getPrecoHora() const {
    return precoHora_;
}

void Quadra::setPrecoHora(double precoHora) {
    if (precoHora > 0) precoHora_ = precoHora;
}

bool Quadra::isAtiva() const {
    return ativa_;
}

void Quadra::setAtiva(bool ativa) {
    ativa_ = ativa;
}
// A quadra passa a ser dona da nova estrategia (ela da o delete). Se for nullptr, nao muda nada.
void Quadra::setEstrategiaPreco(std::unique_ptr<EstrategiaPreco> novaEstrategia) {
    if (novaEstrategia) {
        estrategia_ = std::move(novaEstrategia);
    }
}

const EstrategiaPreco* Quadra::getEstrategia() const {
    return estrategia_.get();
}

const PoliticaCancelamento* Quadra::getPolitica() const {
    return politica_.get();
}

int Quadra::getReclamacoes() const {
    return reclamacoes_;
}

void Quadra::adicionarReclamacao() {
    reclamacoes_++;
}

// ----- Coberta --------------------------------------------------------------
QuadraCoberta::QuadraCoberta(const std::string& nome, const std::string& localizacao,
                             const TipoQuadra tipos[], int qtdTipos, double precoHora,
                             TipoPolitica tipoPolitica, std::unique_ptr<EstrategiaPreco> estrategia)
    : Quadra(nome, localizacao, tipos, qtdTipos, precoHora, tipoPolitica, std::move(estrategia)) {}
// A versao sem horario calcula o valor base com o preco/hora, e depois soma o adicional de 15%.
double QuadraCoberta::calcularValorReserva(int duracao) const {
    return Quadra::calcularValorReserva(duracao) * 1.15;
}
// A versao com horario calcula o valor base com a estrategia, e depois soma o adicional de 15%.
double QuadraCoberta::calcularValorReserva(int duracao, int horarioInicio) const {
    return Quadra::calcularValorReserva(duracao, horarioInicio) * 1.15;
}
// Retorna a categoria da quadra, que e "Coberta (+15%)".
std::string QuadraCoberta::getCategoria() const {
    return "Coberta (+15%)";
}

// ----- Iluminada ------------------------------------------------------------
QuadraIluminada::QuadraIluminada(const std::string& nome, const std::string& localizacao,
                                 const TipoQuadra tipos[], int qtdTipos, double precoHora,
                                 TipoPolitica tipoPolitica, std::unique_ptr<EstrategiaPreco> estrategia)
    : Quadra(nome, localizacao, tipos, qtdTipos, precoHora, tipoPolitica, std::move(estrategia)) {}

double QuadraIluminada::calcularValorReserva(int duracao) const {
    return Quadra::calcularValorReserva(duracao);
}
// A versao com horario calcula o valor base com a estrategia, e depois soma o adicional de R$ 10/h para as horas a partir das 18h.
double QuadraIluminada::calcularValorReserva(int duracao, int horarioInicio) const {
    return Quadra::calcularValorReserva(duracao, horarioInicio) +
           ADICIONAL_NOTURNO_POR_HORA * horasNoturnas(horarioInicio, duracao);
}

std::string QuadraIluminada::getCategoria() const {
    return "Iluminada (descoberta, +R$ 10/h após 18h)";
}

// ----- Premium --------------------------------------------------------------
QuadraPremium::QuadraPremium(const std::string& nome, const std::string& localizacao,
                             const TipoQuadra tipos[], int qtdTipos, double precoHora,
                             TipoPolitica tipoPolitica, std::unique_ptr<EstrategiaPreco> estrategia)
    : QuadraCoberta(nome, localizacao, tipos, qtdTipos, precoHora, tipoPolitica, std::move(estrategia)) {}
// Premium combina cobertura e iluminação em um único adicional de 20%.
// O adicional substitui, e não acumula, os adicionais isolados de Coberta e Iluminada.
double QuadraPremium::calcularValorReserva(int duracao) const {
    return Quadra::calcularValorReserva(duracao) * 1.20;
}

double QuadraPremium::calcularValorReserva(int duracao, int horarioInicio) const {
    return Quadra::calcularValorReserva(duracao, horarioInicio) * 1.20;
}

std::string QuadraPremium::getCategoria() const {
    return "Premium (coberta + iluminada, +20%)";
}
