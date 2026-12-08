# Gerenciador de Reservas de Quadras
#
#   make            -> compila e gera o programa "reservas" (usa o CMake; baixa o SFML 3 sozinho se precisar)
#   make run        -> compila (se precisar) e abre o modo interativo (janela)
#   make run-lote   -> compila (se precisar) e roda o modo headless com exemplos/entrada.txt,
#                      gerando saida.txt (sem abrir janela)
#   make clean      -> apaga os arquivos gerados (pastas build/ e build-cmake/ e o programa)
#
# No Windows com MinGW:  make GERADOR="MinGW Makefiles"

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude -MMD -MP
GERADOR ?=

# Regras do sistema (sem interface): compartilhadas pela GUI e pelo Headless.
PASTAS_DOMINIO = modelos politicas estrategias sistema util
FONTES_DOMINIO = $(foreach p,$(PASTAS_DOMINIO),$(wildcard src/$(p)/*.cpp))
OBJ_DOMINIO = $(FONTES_DOMINIO:src/%.cpp=build/%.o)
OBJ_HEADLESS = build/main_lote.o

# O programa completo (com janela) e montado pelo CMake, que acha ou baixa o SFML 3.
reservas:
	cmake -S . -B build-cmake -DBUILD_GUI=ON -DBUILD_HEADLESS=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5 $(if $(GERADOR),-G "$(GERADOR)")
	cmake --build build-cmake -j4

run: reservas
	./reservas

# O Headless e compilado separadamente: nao depende da GUI, de SFML nem do CMake.
run-lote: reservas-lote
	./reservas-lote exemplos/entrada.txt saida.txt
	@echo "Resultado gravado em saida.txt"

reservas-lote: $(OBJ_HEADLESS) $(OBJ_DOMINIO)
	$(CXX) $^ -o $@


build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@


clean:
	rm -rf build build-cmake reservas reservas.exe reservas-lote reservas-lote.exe saida.txt

# Dependencias dos cabecalhos (geradas pelo -MMD): mexer num .hpp recompila o que usa ele.
-include $(OBJ_DOMINIO:.o=.d) $(OBJ_HEADLESS:.o=.d)

.PHONY: reservas run run-lote clean
