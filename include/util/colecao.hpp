#ifndef COLECAO_HPP
#define COLECAO_HPP

#include <memory>
#include <stdexcept>
#include <utility>

// Lista de ponteiros que cresce sozinha (sem limite fixo de tamanho).
// Feita so com array e new/delete, sem vector.
//
// A Colecao e DONA dos objetos: no destrutor ela da delete em cada um.
// O tipo T precisa ter o metodo getId() (todas as classes do dominio tem).
// A implementação usa um array dinâmico de ponteiros, sem std::vector.
// Os objetos são destruídos pela coleção. A inserção recebe um
// std::unique_ptr para tornar explícita a transferência de propriedade.
template <typename T>
class Colecao {
public:
    Colecao() {
        capacidade_ = 8;
        tamanho_ = 0;
        itens_ = new T*[capacidade_];
    }

    ~Colecao() {
        for (int i = 0; i < tamanho_; i++) {
            delete itens_[i];
        }
        delete[] itens_;
    }

    // Recebe a propriedade de forma explicita. Se a insercao falhar, o unique_ptr
    // continua dono do objeto e o libera automaticamente.

    void adicionar(std::unique_ptr<T> item) {
        if (!item) {
            throw std::invalid_argument("Colecao::adicionar: ponteiro nulo");
        }
        for (int i = 0; i < tamanho_; ++i) {
            if (itens_[i] == item.get()) {
                // O objeto ja pertence a esta colecao; descarta o segundo controle
                // sem destruir o objeto que continua sob propriedade da primeira entrada.
                item.release();
                throw std::invalid_argument("Colecao::adicionar: ponteiro ja pertence a colecao");
            }
        }
        if (tamanho_ == capacidade_) {
            aumentar();
        }
        itens_[tamanho_++] = item.release();
    }

    int tamanho() const {
        return tamanho_;
    }

    // nullptr se a posicao for invalida.
    T* obter(int indice) const {
        if (indice < 0 || indice >= tamanho_) {
            return nullptr;
        }
        return itens_[indice];
    }

    // Remove e destrói o item identificado, preservando a ordem dos demais.
    bool removerPorId(int id) {
        for (int i = 0; i < tamanho_; ++i) {
            if (itens_[i]->getId() == id) {
                delete itens_[i];
                for (int j = i; j < tamanho_ - 1; ++j) itens_[j] = itens_[j + 1];
                --tamanho_;
                return true;
            }
        }
        return false;
    }

    // nullptr se nenhum item tiver esse id.
    T* buscarPorId(int id) const {
        for (int i = 0; i < tamanho_; i++) {
            if (itens_[i]->getId() == id) {
                return itens_[i];
            }
        }
        return nullptr;
    }

private:
    // A colecao e proprietaria dos itens: nao pode ser copiada nem movida
    // implicitamente, evitando dois objetos liberarem o mesmo ponteiro.
    Colecao(const Colecao&) = delete;
    Colecao& operator=(const Colecao&) = delete;
    Colecao(Colecao&&) = delete;
    Colecao& operator=(Colecao&&) = delete;

    // Dobra a capacidade: cria um array maior, copia os ponteiros e apaga o antigo.
    void aumentar() {
        int novaCapacidade = capacidade_ * 2;
        T** novos = new T*[novaCapacidade];
        for (int i = 0; i < tamanho_; i++) {
            novos[i] = itens_[i];
        }
        delete[] itens_;
        itens_ = novos;
        capacidade_ = novaCapacidade;
    }

    T** itens_;
    int tamanho_;
    int capacidade_;
};

#endif
