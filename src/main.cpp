#include <iostream>
#include <string>
#include "gui/app.hpp"
#include "sistema/processadorLote.hpp"

// Dois modos de operacao:
//   ./reservas                          -> modo interativo (janela SFML)
//   ./reservas --lote entrada saida     -> modo headless (sem janela)
int main(int argc, char* argv[]) {
    if (argc >= 2 && std::string(argv[1]) == "--lote") {
        if (argc != 4) {
            std::cerr << "Uso: " << argv[0] << " --lote arquivo_entrada arquivo_saida\n";
            return 1;
        }
        SistemaGestao sistema;
        ProcessadorLote lote(sistema);
        if (!lote.processar(argv[2], argv[3])) {
            std::cerr << lote.getErro() << "\n";
            return 1;
        }
        std::cout << "Simulacao concluida: " << lote.getQtdComandos() << " comandos, "
                  << lote.getQtdErros() << " com erro. Saida em " << argv[3] << "\n";
        return 0;
    }

    bool temFonte = false;
    ui::fonte(&temFonte);
    if (!temFonte) {
        sf::err() << "Nenhuma fonte encontrada. Coloque um arquivo .ttf em assets/fonte.ttf\n";
        return 1;
    }
    App app;
    app.executar();
    return 0;
}
