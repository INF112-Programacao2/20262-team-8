#ifndef DATA_HPP
#define DATA_HPP

#include <string>

// Datas internas usam AAAA-MM-DD; entradas e exibicoes usam DD/MM/AAAA.

class Data {
public:

    static bool valida(const std::string& data);

    static std::string paraISO(const std::string& dataBR);

    static std::string paraBR(const std::string& dataISO);

    static int diferencaEmDias(const std::string& de, const std::string& ate);
};

#endif
