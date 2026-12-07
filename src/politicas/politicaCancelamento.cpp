#include "politicas/politicaCancelamento.hpp"
#include "politicas/politicaFlexivel.hpp"
#include "politicas/politicaModerada.hpp"
#include "politicas/politicaRigida.hpp"
#include "sistema/excecoes.hpp"

std::unique_ptr<PoliticaCancelamento> criarPolitica(TipoPolitica tipo) {
    switch (tipo) {
        case TipoPolitica::Moderada:
            return std::make_unique<PoliticaModerada>();
        case TipoPolitica::Rigida:
            return std::make_unique<PoliticaRigida>();
        case TipoPolitica::Flexivel:
            return std::make_unique<PoliticaFlexivel>();
    }
    throw ErroConfiguracao("Tipo de política de cancelamento desconhecido.");
}
