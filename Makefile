# ============================================================
# GERENCIADOR DE RESERVAS DE QUADRAS
# ============================================================
#
# COMANDOS:
#
# Linux / Ubuntu / WSL:
#   make          -> compila a interface grafica usando CMake.
#   make run      -> compila (se necessario) e abre a interface.
#   make run-lote -> compila e executa o modo Headless.
#   make clean    -> remove os arquivos gerados.
#
# Windows / PowerShell com MinGW:
#   mingw32-make GERADOR="MinGW Makefiles"
#   mingw32-make run
#   mingw32-make run-lote
#   mingw32-make clean
#
# OBSERVACOES:
# - A interface grafica utiliza SFML 3.
# - O CMake baixa a SFML automaticamente quando necessario.
# - O modo Headless nao depende da SFML.
# - Os arquivos intermediarios do Headless ficam em build/.
# - Nao compartilhe build/ e build-cmake entre Windows e WSL.

# ============================================================
# CONFIGURACOES GERAIS
# ============================================================

.DEFAULT_GOAL := reservas

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

GERADOR ?=

# Detecta o ambiente Windows.
ifeq ($(OS),Windows_NT)
    EXE_EXT = .exe
    EXEC_GUI = .\reservas.exe
    EXEC_LOTE = .\reservas-lote.exe
else
    EXE_EXT =
    EXEC_GUI = ./reservas
    EXEC_LOTE = ./reservas-lote
endif

# ============================================================
# ARQUIVOS DO MODO HEADLESS
# ============================================================

# Diretorios que contem as classes compartilhadas.
PASTAS_DOMINIO = modelos politicas estrategias sistema util

# Arquivos-fonte do dominio.
FONTES_DOMINIO = $(foreach p,$(PASTAS_DOMINIO),$(wildcard src/$(p)/*.cpp))

# Objetos gerados dentro de build/.
OBJ_DOMINIO = $(FONTES_DOMINIO:src/%.cpp=build/%.o)

# Arquivo principal do modo Headless.
OBJ_HEADLESS = build/main_lote.o

# Arquivos de dependencias dos cabecalhos.
DEP_DOMINIO = $(OBJ_DOMINIO:.o=.d)
DEP_HEADLESS = $(OBJ_HEADLESS:.o=.d)

# ============================================================
# INTERFACE GRAFICA
# ============================================================

# Compila a interface grafica utilizando CMake.
# A SFML 3 e obtida automaticamente pelo CMake se necessario.

reservas:
	cmake -S . -B build-cmake -DBUILD_GUI=ON -DBUILD_HEADLESS=OFF $(if $(GERADOR),-G "$(GERADOR)")
	cmake --build build-cmake -j4

# Executa a interface grafica.
run: reservas
	$(EXEC_GUI)

# ============================================================
# MODO HEADLESS
# ============================================================

# Compila e executa o processamento em lote.
# Nao utiliza SFML nem depende da compilacao grafica.

run-lote: reservas-lote
	$(EXEC_LOTE) exemplos/entrada.txt saida.txt
	@echo "Resultado gravado em saida.txt"

# Gera o executavel do modo Headless.
reservas-lote: $(OBJ_HEADLESS) $(OBJ_DOMINIO)
	$(CXX) $^ -o $@$(EXE_EXT)

# ============================================================
# COMPILACAO DOS ARQUIVOS OBJETO
# ============================================================

# Cria o diretorio correspondente e compila o arquivo.
# Os arquivos .o e .d ficam dentro de build/.

build/%.o: src/%.cpp
	@cmake -E make_directory "$(@D)"
	$(CXX) $(CXXFLAGS) -MMD -MP -MF "$(@:.o=.d)" -c "$<" -o "$@"

# ============================================================
# LIMPEZA
# ============================================================

# Remove diretorios, executaveis e resultados gerados.
clean:
	cmake -E rm -rf build build-cmake reservas reservas.exe reservas-lote reservas-lote.exe saida.txt

# ============================================================
# DEPENDENCIAS DOS CABECALHOS
# ============================================================

-include $(DEP_DOMINIO) $(DEP_HEADLESS)

# ============================================================
# ALVOS QUE NAO REPRESENTAM ARQUIVOS
# ============================================================

.PHONY: reservas run run-lote clean