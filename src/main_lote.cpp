#include <iostream>
#include <string>
#include <exception>
#include "sistema/processadorLote.hpp"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " arquivo_entrada arquivo_saida\n";
        return 1;
    }

    try {
        SistemaGestao sistema;
        ProcessadorLote lote(sistema);
        if (!lote.processar(argv[1], argv[2])) {
            std::cerr << lote.getErro() << "\n";
            return 1;
        }

        std::cout << "Simulacao concluida: " << lote.getQtdComandos()
                  << " comandos, " << lote.getQtdErros()
                  << " com erro. Saida em " << argv[2] << "\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "Falha inesperada no modo em lote: " << erro.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Falha inesperada de origem desconhecida no modo em lote.\n";
        return 1;
    }
}
