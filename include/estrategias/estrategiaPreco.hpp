#ifndef ESTRATEGIA_PRECO_HPP
#define ESTRATEGIA_PRECO_HPP

#include <memory>
#include <string>
#include "enums/TipoEstrategia.hpp"

// Estrategia de preco (padrao Strategy): cada subclasse decide como calcular
// o valor base de uma reserva. A quadra usa uma estrategia e pode troca-la.
// Implementações concretas definem regras como preço padrão, mensalista
// e horário de pico. A Quadra mantém a estratégia escolhida por composição.
class EstrategiaPreco {
public:
    virtual ~EstrategiaPreco() {}

    // Recebe o preco base/hora, a duracao e o horario de inicio.

    virtual double calcularPreco(double precoBaseHora, int duracao, int horarioInicio) const = 0;
    virtual std::string getNome() const = 0;
    virtual std::string getDescricao() const = 0;
};
//ponteiro inteligente para a função que cria a estratégia de preço com base no tipo fornecido
std::unique_ptr<EstrategiaPreco> criarEstrategia(TipoEstrategia tipo);

#endif
