#include "estrategias/estrategiaPreco.hpp"
#include "estrategias/estrategiaMensalista.hpp"
#include "estrategias/estrategiaPadrao.hpp"
#include "estrategias/estrategiaPico.hpp"
#include "sistema/excecoes.hpp"
//ponteiro inteligente para a função que cria a estratégia de preço com base no tipo fornecido
std::unique_ptr<EstrategiaPreco> criarEstrategia(TipoEstrategia tipo) {
    switch (tipo) {
        case TipoEstrategia::Mensalista:
            return std::make_unique<EstrategiaMensalista>();
        case TipoEstrategia::Pico:
            return std::make_unique<EstrategiaPico>();
        case TipoEstrategia::Padrao:
            return std::make_unique<EstrategiaPadrao>();
    }
    throw ErroConfiguracao("Tipo de estratégia de preço desconhecido.");
}
