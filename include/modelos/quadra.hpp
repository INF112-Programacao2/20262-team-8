#ifndef QUADRA_HPP
#define QUADRA_HPP

#include <string>
#include <memory>
#include "enums/TipoQuadra.hpp"
#include "enums/TipoPolitica.hpp"
#include "politicas/politicaCancelamento.hpp"
#include "estrategias/estrategiaPreco.hpp"

std::string nomeTipoQuadra(TipoQuadra tipo);

// ---------------------------------------------------------------------------
// Quadra (base): categoria "Simples" (descoberta e sem iluminacao), sem acrescimos.
//
// Existem duas formas de calcular o preco:
//  - as subclasses (Coberta, Iluminada, Premium) somam os seus adicionais;
//  - a EstrategiaPreco (Padrao, Mensalista, Pico) calcula o valor base.
// A estrategia padrao nao altera nada (preco/hora x duracao).
// ---------------------------------------------------------------------------
// A classe base representa a categoria Simples. As classes derivadas
// especializam o cálculo do preço por polimorfismo. Cada espaço também
// possui uma estratégia de preço e uma política de cancelamento, ambas
// sob sua propriedade exclusiva por meio de std::unique_ptr.
class Quadra {
public:
    static const int MAX_TIPOS = 11;

    // O id e gerado automaticamente. Se nao passar estrategia, usa a Padrao.
    // A propriedade da estrategia e transferida por std::unique_ptr.
    Quadra(const std::string& nome, const std::string& localizacao, const TipoQuadra tipos[],
           int qtdTipos, double precoHora, TipoPolitica tipoPolitica = TipoPolitica::Flexivel,
           std::unique_ptr<EstrategiaPreco> estrategia = nullptr);
    virtual ~Quadra();  // obrigatorio quando ha heranca

    // Sobrecarga: sem horario (nao sabe se ha iluminacao noturna) e com horario.
    // A versao sem horario e so uma estimativa de dia: usa o preco/hora (e o adicional
    // da categoria), sem estrategia e sem adicional noturno. O sistema usa a com horario.

    virtual double calcularValorReserva(int duracao) const;

    virtual double calcularValorReserva(int duracao, int horarioInicio) const;
    virtual std::string getCategoria() const;
    // Getters e setters
    int getId() const;
    std::string getNome() const;
    std::string getLocalizacao() const;
    int getQtdTipos() const;
    TipoQuadra getTipo(int indice) const;  // lanca std::out_of_range se o indice for invalido
    std::string tiposComoTexto() const;
    double getPrecoHora() const;
    bool isAtiva() const;
    const EstrategiaPreco* getEstrategia() const;

    // Politica de cancelamento (cada quadra tem a sua)
    const PoliticaCancelamento* getPolitica() const;

    // Reclamacoes recebidas (avaliacoes com nota 1 ou 2)
    int getReclamacoes() const;

private:
    friend class ServicoQuadras;
    friend class ServicoAvaliacoes;

    void setNome(const std::string& nome);
    void setLocalizacao(const std::string& localizacao);
    void setPrecoHora(double precoHora);
    void setAtiva(bool ativa);
    // Recebe a nova estrategia por transferencia de propriedade.
    void setEstrategiaPreco(std::unique_ptr<EstrategiaPreco> novaEstrategia);
    void adicionarReclamacao();

    // A quadra e dona exclusiva da politica e da estrategia,
    // por isso nao pode ser copiada.
    Quadra(const Quadra&) = delete;
    Quadra& operator=(const Quadra&) = delete;
    Quadra(Quadra&&) = delete;
    Quadra& operator=(Quadra&&) = delete;

    int id_;
    std::string nome_;
    std::string localizacao_;
    TipoQuadra tipos_[MAX_TIPOS];
    int qtdTipos_;
    double precoHora_;
    bool ativa_;
    // A estratégia e a política têm propriedade exclusiva desta quadra.
    std::unique_ptr<EstrategiaPreco> estrategia_;
    std::unique_ptr<PoliticaCancelamento> politica_;
    int reclamacoes_;
};

// ---------------------------------------------------------------------------
// Coberta: +15% no valor.
// ---------------------------------------------------------------------------

class QuadraCoberta : public Quadra {
public:
    QuadraCoberta(const std::string& nome, const std::string& localizacao,
                  const TipoQuadra tipos[], int qtdTipos, double precoHora,
                  TipoPolitica tipoPolitica = TipoPolitica::Flexivel,
                  std::unique_ptr<EstrategiaPreco> estrategia = nullptr);
    double calcularValorReserva(int duracao) const override;
    double calcularValorReserva(int duracao, int horarioInicio) const override;
    std::string getCategoria() const override;
};

// ---------------------------------------------------------------------------
// Iluminada: +R$ 10 por hora para as horas a partir das 18h.
// ---------------------------------------------------------------------------

class QuadraIluminada : public Quadra {
public:
    QuadraIluminada(const std::string& nome, const std::string& localizacao,
                    const TipoQuadra tipos[], int qtdTipos, double precoHora,
                    TipoPolitica tipoPolitica = TipoPolitica::Flexivel,
                    std::unique_ptr<EstrategiaPreco> estrategia = nullptr);
    double calcularValorReserva(int duracao) const override;
    double calcularValorReserva(int duracao, int horarioInicio) const override;
    std::string getCategoria() const override;
};

// ---------------------------------------------------------------------------
// Premium: coberta + iluminada, com adicional unico de 20% sobre o valor calculado.
//- ---------------------------------------------------------------------------

class QuadraPremium : public QuadraCoberta {
public:
    QuadraPremium(const std::string& nome, const std::string& localizacao,
                  const TipoQuadra tipos[], int qtdTipos, double precoHora,
                  TipoPolitica tipoPolitica = TipoPolitica::Flexivel,
                  std::unique_ptr<EstrategiaPreco> estrategia = nullptr);
    double calcularValorReserva(int duracao) const override;
    double calcularValorReserva(int duracao, int horarioInicio) const override;
    std::string getCategoria() const override;
};

#endif
