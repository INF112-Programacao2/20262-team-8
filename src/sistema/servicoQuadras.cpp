#include "sistema/servicoQuadras.hpp"
#include "sistema/excecoes.hpp"
#include "util/limitesEntrada.hpp"
#include <cmath>
#include <memory>
#include <utility>

ServicoQuadras::ServicoQuadras(Mensagens& mensagens) : mensagens_(mensagens) {}
// Cadastra uma quadra com nome, localizacao, preco por hora, categoria, tipos e politica de cancelamento. Retorna o id da quadra, ou -1 se der erro.
int ServicoQuadras::cadastrar(const std::string& nome, const std::string& localizacao,
                              double precoHora, Categoria categoria, const TipoQuadra tipos[],
                              int qtdTipos, TipoPolitica politica) {
    mensagens_.limpar();
    if (nome.empty()) {
        throw ErroValidacao("O nome da quadra não pode ficar vazio.");
    }
    if (nome.size() > LimitesEntrada::NOME_ESPACO) {
        throw ErroLimite("O nome do espaço excede 120 caracteres.");
    }
    if (localizacao.empty()) {
        throw ErroValidacao("A localização da quadra não pode ficar vazia.");
    }
    if (localizacao.size() > LimitesEntrada::LOCALIZACAO) {
        throw ErroLimite("A localização excede 240 caracteres.");
    }
    if (!std::isfinite(precoHora) || precoHora <= 0) {
        throw ErroValidacao("Digite um preço válido maior que zero.");
    }
    if (qtdTipos < 1 || tipos == nullptr) {
        throw ErroValidacao("Selecione ao menos uma modalidade; espaço não cadastrado.");
    }
    if (qtdTipos > Quadra::MAX_TIPOS) {
        throw ErroLimite("A quantidade de modalidades excede o limite permitido.");
    }

    // Cada categoria e uma classe diferente; todas ficam guardadas como Quadra*.
    std::unique_ptr<Quadra> nova;
    switch (categoria) {
        case Categoria::Simples:
            nova = std::make_unique<Quadra>(nome, localizacao, tipos, qtdTipos, precoHora, politica);
            break;
        case Categoria::Coberta:
            nova = std::make_unique<QuadraCoberta>(nome, localizacao, tipos, qtdTipos, precoHora, politica);
            break;
        case Categoria::Iluminada:
            nova = std::make_unique<QuadraIluminada>(nome, localizacao, tipos, qtdTipos, precoHora, politica);
            break;
        case Categoria::Premium:
            nova = std::make_unique<QuadraPremium>(nome, localizacao, tipos, qtdTipos, precoHora, politica);
            break;
        default:
            throw ErroConfiguracao("Categoria de espaço esportivo desconhecida.");
    }

    const int id = nova->getId();
    quadras_.adicionar(std::move(nova));
    return id;
}
// Alterna o status ativo/inativo da quadra. Retorna true se conseguiu, false se nao existe a quadra.
bool ServicoQuadras::alternarAtiva(int quadraId) {
    mensagens_.limpar();
    Quadra* quadra = achar(quadraId);
    if (quadra == nullptr) {
        throw ErroNaoEncontrado("Selecione uma quadra.");
    }
    quadra->setAtiva(!quadra->isAtiva());
    return true;
}
// Define o preco por hora da quadra. Retorna true se conseguiu, false se nao existe a quadra ou o preco for invalido.
bool ServicoQuadras::definirPreco(int quadraId, double precoHora) {
    mensagens_.limpar();
    Quadra* quadra = achar(quadraId);
    if (quadra == nullptr) {
        throw ErroNaoEncontrado("Selecione uma quadra.");
    }
    if (!std::isfinite(precoHora) || precoHora <= 0) {
        throw ErroValidacao("O preço por hora deve ser maior que zero.");
    }
    quadra->setPrecoHora(precoHora);
    mensagens_.aviso("Novo preço-base aplicado às próximas reservas.");
    return true;
}
// Edita os dados da quadra (nome, localizacao e preco). Retorna true se conseguiu, false se nao existe a quadra ou algum dado for invalido.
bool ServicoQuadras::editar(int quadraId, const std::string& nome,
                           const std::string& localizacao, double precoHora) {
    mensagens_.limpar();
    Quadra* quadra = achar(quadraId);
    if (quadra == nullptr) { throw ErroNaoEncontrado("Selecione uma quadra."); }
    if (nome.empty() || localizacao.empty()) {
        throw ErroValidacao("Nome e localização não podem ficar vazios.");
    }
    if (nome.size() > LimitesEntrada::NOME_ESPACO ||
        localizacao.size() > LimitesEntrada::LOCALIZACAO) {
        throw ErroLimite("Nome ou localização excede o tamanho máximo permitido.");
    }
    if (!std::isfinite(precoHora) || precoHora <= 0) {
        throw ErroValidacao("O preço por hora deve ser maior que zero.");
    }
    quadra->setNome(nome);
    quadra->setLocalizacao(localizacao);
    quadra->setPrecoHora(precoHora);
    mensagens_.aviso("Dados e preço da quadra atualizados.");
    return true;
}
// Exclui a quadra do sistema. Retorna true se conseguiu, false se nao existe a quadra.
bool ServicoQuadras::excluir(int quadraId) {
    mensagens_.limpar();
    if (!quadras_.removerPorId(quadraId)) {
        throw ErroNaoEncontrado("A quadra selecionada não foi encontrada.");
    }
    return true;
}
// Troca a estrategia de preco da quadra (vale para as proximas reservas). Retorna true se conseguiu, false se nao existe a quadra.
bool ServicoQuadras::definirEstrategia(int quadraId, TipoEstrategia tipo) {
    mensagens_.limpar();
    Quadra* quadra = achar(quadraId);
    if (quadra == nullptr) {
        throw ErroNaoEncontrado("Selecione uma quadra.");
    }
    // A quadra passa a ser dona da nova estrategia e apaga a anterior.
    quadra->setEstrategiaPreco(criarEstrategia(tipo));
    const EstrategiaPreco* estrategia = quadra->getEstrategia();
    mensagens_.aviso("Estratégia " + estrategia->getNome() + " (" + estrategia->getDescricao() +
                     "): vale para as próximas reservas.");
    return true;
}

Quadra* ServicoQuadras::achar(int id) const {
    return quadras_.buscarPorId(id);
}

int ServicoQuadras::quantidade() const {
    return quadras_.tamanho();
}

Quadra* ServicoQuadras::obter(int indice) const {
    return quadras_.obter(indice);
}
