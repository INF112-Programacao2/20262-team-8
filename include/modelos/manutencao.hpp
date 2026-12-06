#ifndef MANUTENCAO_HPP
#define MANUTENCAO_HPP

#include <string>

// Periodo em que uma quadra esta interditada (piso quebrado, rede rasgada etc.).
// Enquanto estiver aberta, a quadra nao aceita reservas nas datas cobertas.
// Enquanto estiver aberta, a manutenção pode impedir novas reservas nas
// datas abrangidas pelo período cadastrado.
class Manutencao {
public:
    // O id e gerado automaticamente.
    Manutencao(int quadraId, const std::string& dataInicio, const std::string& dataFim,
               const std::string& motivo);

    int getId() const;
    int getQuadraId() const;
    std::string getDataInicio() const;
    std::string getDataFim() const;
    std::string getMotivo() const;
    bool estaAberta() const;
    void encerrar();

    // As datas internas em AAAA-MM-DD podem ser comparadas como texto.
    bool cobreData(const std::string& data) const;

private:
    int id_;
    int quadraId_;
    std::string dataInicio_;
    std::string dataFim_;
    std::string motivo_;
    bool aberta_;
};

#endif
