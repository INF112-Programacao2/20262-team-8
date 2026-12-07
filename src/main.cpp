#include <iostream>
#include <string>
#include <exception>
#include "gui/app.hpp"

// Modo interativo (janela SFML). O modo headless (em lote) fica em main_lote.cpp
// e e executado por "make run-lote".
int main(int, char* argv[]) {
    // Guarda a pasta do executavel para achar assets/fonte.ttf de qualquer lugar.
    std::string caminhoExe = argv[0];
    std::string::size_type barra = caminhoExe.find_last_of("/\\");
    if (barra != std::string::npos) {
        ui::pastaBase() = caminhoExe.substr(0, barra + 1);
    }

    bool temFonte = false;
    ui::fonte(&temFonte);
    if (!temFonte) {
        sf::err() << "Nenhuma fonte encontrada. Coloque um arquivo .ttf em assets/fonte.ttf\n";
        return 1;
    }
    try {
        App app;
        app.executar();
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "Nao foi possivel iniciar a interface grafica: " << erro.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Nao foi possivel iniciar a interface grafica: erro desconhecido.\n";
        return 1;
    }
}
