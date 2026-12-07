<div align="center">

# 🏟️ Gerenciador de Reservas de Espaços Esportivos

### Sistema de gerenciamento de quadras, clientes, reservas e avaliações.

[![Linguagem](https://img.shields.io/badge/Linguagem-C%2B%2B17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![Interface](https://img.shields.io/badge/Interface-SFML%203-75A843?style=for-the-badge)](https://www.sfml-dev.org/)
[![Build](https://img.shields.io/badge/Build-CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white)](https://cmake.org/)
[![Automação](https://img.shields.io/badge/Compilação-GNU%20Make-2D6A9F?style=for-the-badge&logo=gnu&logoColor=white)](https://www.gnu.org/software/make/)

[![Instituição](https://img.shields.io/badge/Universidade-UFV-174A7E?style=flat-square)](https://www.ufv.br/)
[![Disciplina](https://img.shields.io/badge/Disciplina-INF%20112-2878B5?style=flat-square)](https://www.ufv.br/)
[![Curso](https://img.shields.io/badge/Curso-Ci%C3%AAncia%20da%20Computa%C3%A7%C3%A3o-3D91C9?style=flat-square)](https://www.ufv.br/)

<br>

**Uma aplicação para conectar clientes, gestores e espaços esportivos em um único sistema.**

</div>

---

## 📌 Navegação

- [Sobre o projeto](#-sobre-o-projeto)
- [Funcionalidades](#-funcionalidades)
- [Tecnologias](#-tecnologias-e-ferramentas)
- [Arquitetura e diagrama de classes](#-arquitetura-e-diagrama-de-classes)
- [Interface do sistema](#-interface-do-sistema)
- [Organização dos diretórios](#-organização-dos-diretórios)
- [Requisitos e instalação](#-requisitos-e-instalação)
- [Compilação e execução](#-compilação-e-execução)
- [Modo em lote](#-modo-em-lote-headless)
- [Equipe](#-equipe)

---

## 🎯 Sobre o projeto  

O **Gerenciador de Reservas de Espaços Esportivos** é uma aplicação desenvolvida em C++ para organizar o cadastro e a administração de espaços esportivos, clientes, reservas, avaliações e períodos de manutenção.

O sistema possui dois perfis de navegação:

| **👤 Cliente** | **🛠️ Gestor** |
|---|---|
| Consulta espaços e modalidades disponíveis. | Cadastra e administra espaços esportivos. |
| Verifica disponibilidade e realiza reservas. | Configura preços e estratégias de precificação. |
| Acompanha e cancela suas reservas. | Consulta reservas e avaliações recebidas. |
| Avalia reservas concluídas. | Gerencia manutenções e operações das reservas. |

> **Escopo da versão:** a escolha entre cliente e gestor organiza a navegação da interface. Não há autenticação por senha nem contas individuais de gestores.

## ⚙️ Funcionalidades  

### 👤 Área do cliente
- Identificação do cliente na sessão.
- Consulta dos espaços esportivos e modalidades disponíveis.
- Consulta de disponibilidade.
- Criação e cancelamento de reservas.
- Consulta das próprias reservas.
- Avaliação de reservas concluídas.

### 🛠️ Área do gestor
- Cadastro, edição e exclusão de espaços esportivos.
- Ativação e desativação de espaços.
- Definição do preço-base e da estratégia de precificação.
- Consulta das reservas recebidas.
- Conclusão de reservas e registro de faltas.
- Consulta das avaliações recebidas.
- Registro e encerramento de períodos de manutenção.

### 📋 Regras de negócio
- Cálculo do preço conforme a estratégia selecionada e a categoria do espaço.
- Aplicação de políticas de cancelamento com diferentes percentuais de reembolso.
- Verificação de conflitos de horário e disponibilidade.
- Bloqueio de clientes após três faltas sem aviso.
- Registro de avaliações vinculadas a reservas concluídas.
- Tratamento de reclamações e destaque de espaços conforme as avaliações.
- Bloqueio de reservas durante períodos de manutenção e tratamento das reservas afetadas.

---

## 🧰 Tecnologias e ferramentas  

<div align="center">

| Tecnologia | Aplicação no projeto |
|---|---|
| [![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus)](https://isocpp.org/) **C++17** | Linguagem de desenvolvimento |
| [![SFML 3](https://img.shields.io/badge/SFML-3-75A843?style=flat-square)](https://www.sfml-dev.org/) **SFML 3** | Interface gráfica |
| [![CMake](https://img.shields.io/badge/CMake-build-064F8C?style=flat-square&logo=cmake)](https://cmake.org/) **CMake** | Configuração e geração da compilação gráfica |
| [![Make](https://img.shields.io/badge/GNU-Make-2D6A9F?style=flat-square&logo=gnu)](https://www.gnu.org/software/make/) **GNU Make** | Comandos padronizados de compilação e execução |
| **Git** | Controle de versão |

</div>

## 🧩 Arquitetura e diagrama de classes  

A arquitetura organiza as responsabilidades em modelos de domínio, serviços, políticas, estratégias e utilitários. A classe `SistemaGestao` atua como **fachada**, centralizando o acesso aos serviços do sistema.

### Principais componentes

- **`SistemaGestao`:** fachada que coordena os serviços.
- **Serviços:** responsáveis pelas operações de clientes, quadras, reservas, avaliações e manutenções.
- **Modelos:** representam entidades como `Cliente`, `Quadra`, `Reserva`, `Avaliacao` e `Manutencao`.
- **`EstrategiaPreco`:** abstração para diferentes formas de cálculo do preço.
- **`PoliticaCancelamento`:** abstração para as regras de reembolso.
- **`Colecao<T>`:** coleção genérica proprietária de entidades.
- **`ProcessadorLote`:** executa operações a partir de um arquivo de comandos.

### Diagrama de classes

<div align="center">

<img src="docs/imagens/diagrama-classes.png" alt="Diagrama de classes do Gerenciador de Reservas de Espaços Esportivos" width="100%">

<sub>Diagrama de classes do sistema — relacionamentos, responsabilidades e abstrações.</sub>

</div>

### Conceitos de orientação a objetos e projeto

O código organiza conceitos importantes de Programação II, como:

- **Encapsulamento:** atributos e operações distribuídos nas classes responsáveis por cada conceito.
- **Herança e polimorfismo:** especializações de `Quadra` e implementações concretas das abstrações de estratégia e política.
- **Composição e associação:** relações entre serviços e entidades do domínio.
- **Facade:** `SistemaGestao` oferece um ponto central de acesso aos serviços.
- **Strategy:** permite variar a forma de precificação sem concentrar todas as regras em uma única implementação.
- **Templates:** `Colecao<T>` fornece uma estrutura genérica para diferentes tipos de entidade.
- **Gerenciamento de memória:** uso de `std::unique_ptr` para expressar propriedade exclusiva em pontos específicos do modelo.

---

## 🖥️ Interface do sistema  

As capturas a seguir apresentam as telas da aplicação na sequência definida para a documentação.

### 01 · Tela inicial

Apresenta as duas formas de acesso ao sistema: cliente ou gestor. A partir dessa escolha, cada perfil segue para as funcionalidades correspondentes.

<div align="center">
<img src="docs/imagens/inicio.png" alt="Tela inicial do sistema" width="88%">
</div>

### 02 · Login do cliente

Tela de identificação do cliente, com campos para informar nome e e-mail ou telefone antes de acessar o sistema.

<div align="center">
<img src="docs/imagens/login-cliente.png" alt="Identificação do cliente" width="88%">
</div>

### 03 · Espaços disponíveis para o cliente

Exibe os espaços esportivos cadastrados, suas modalidades, informações principais e disponibilidade para consulta do cliente.

<div align="center">
<img src="docs/imagens/espacos-cliente.png" alt="Espaços disponíveis para o cliente" width="88%">
</div>

### 04 · Realizar reserva

Permite selecionar a data, o horário de início e a duração da reserva. A tela também apresenta uma estimativa do valor antes da confirmação.

<div align="center">
<img src="docs/imagens/realizar-reserva.png" alt="Tela para realizar reserva" width="88%">
</div>

### 05 · Realizar avaliação

Apresenta as reservas elegíveis para avaliação e permite atribuir uma nota e registrar um comentário sobre a experiência.

<div align="center">
<img src="docs/imagens/realizar-avaliacao.png" alt="Tela para realizar avaliação" width="88%">
</div>

### 06 · Espaços do gestor

Reúne os espaços sob responsabilidade do gestor, com informações de modalidade, localização, preço e situação de disponibilidade.

<div align="center">
<img src="docs/imagens/espacos-gestor.png" alt="Espaços administrados pelo gestor" width="88%">
</div>

### 07 · Configurar espaço

Permite atualizar o preço, escolher a estratégia de precificação e administrar a situação do espaço, incluindo ações de manutenção.

<div align="center">
<img src="docs/imagens/configurar-espaco.png" alt="Configuração de espaço esportivo" width="88%">
</div>

### 08 · Cadastrar espaço

Formulário para registrar um novo espaço esportivo, informando nome, localização, preço, categorias, modalidades e configurações iniciais.

<div align="center">
<img src="docs/imagens/cadastrar-novo-espaco.png" alt="Cadastro de novo espaço esportivo" width="88%">
</div>

### 09 · Reservas recebidas

Lista as reservas recebidas pelo gestor e oferece ações para concluir uma reserva, registrar falta ou cancelar o agendamento.

<div align="center">
<img src="docs/imagens/reservas-recebidas.png" alt="Reservas recebidas pelo gestor" width="88%">
</div>

### 10 · Avaliações recebidas

Apresenta as avaliações registradas pelos clientes, com nota, comentário e identificação da reserva ou do espaço avaliado.

<div align="center">
<img src="docs/imagens/avaliacoes-recebidas.png" alt="Avaliações recebidas pelo gestor" width="88%">
</div>

### 11 · Clientes cadastrados

Exibe os clientes identificados no sistema e permite consultar a lista e desbloquear um cliente quando necessário.

<div align="center">
<img src="docs/imagens/clientes-cadastrados.png" alt="Clientes cadastrados no sistema" width="88%">
</div>

---

## 📁 Organização dos diretórios  

Os cabeçalhos (`.hpp`) ficam em `include/` e as implementações (`.cpp`) em `src/`, organizados por subsistema. A implementação da interface gráfica é dividida entre `app.cpp` (ciclo da janela e eventos), `app_acoes.cpp` (ações) e `app_telas.cpp` (desenho das telas).

```text
.
├── assets/                 # Recursos da aplicação, incluindo a fonte
├── docs/
│   └── imagens/            # Diagrama de classes e capturas da interface
├── exemplos/
│   └── entrada.txt         # Exemplo de entrada do modo em lote
├── include/
│   ├── enums/              # Enumerações do domínio
│   ├── estrategias/        # Estratégias de precificação
│   ├── gui/                # Declarações da interface gráfica
│   ├── modelos/            # Entidades do sistema
│   ├── politicas/          # Políticas de cancelamento
│   ├── sistema/            # Fachada, serviços e processamento em lote
│   └── util/               # Coleções, datas e utilitários
├── src/
│   ├── estrategias/
│   ├── gui/
│   ├── modelos/
│   ├── politicas/
│   ├── sistema/
│   ├── util/
│   ├── main.cpp            # Ponto de entrada da interface gráfica
│   └── main_lote.cpp       # Ponto de entrada do modo em lote
├── CMakeLists.txt
├── Makefile
└── README.md
```

---

## 💻 Requisitos e instalação  

Para compilar o projeto, são necessários:

- Compilador compatível com **C++17**.
- **GNU Make**.
- **CMake 3.28 ou superior**.
- **Git**.
- Dependências de sistema necessárias para a SFML 3.
- Conexão com a internet na primeira compilação caso a SFML 3 não esteja instalada, pois a configuração pode baixá-la automaticamente.

### 🐧 Linux / WSL (Ubuntu)

Instale as ferramentas e bibliotecas de desenvolvimento:

```bash
sudo apt update
sudo apt install build-essential cmake git \
  libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
  libfreetype-dev libgl1-mesa-dev libegl1-mesa-dev
```

No WSL, recomenda-se utilizar o WSLg para executar a interface gráfica. Em caso de problemas com a abertura da janela, verifique se o WSL está atualizado.

### 🪟 Windows

Uma opção é utilizar o ambiente **MSYS2 UCRT64**, com compilador MinGW-w64, GNU Make e CMake instalados. Nesse ambiente, a compilação pode ser feita com:

```bash
make GERADOR="MinGW Makefiles"
```

---

## ▶️ Compilação e execução  

Execute os comandos a partir da pasta raiz do repositório.

### 1. Compilar

```bash
make
```

Configura e compila a aplicação com interface gráfica. O CMake é utilizado internamente pelo Makefile.

### 2. Executar

```bash
make run
```

Garante a compilação, caso necessária, e inicia a interface gráfica.

### 3. Limpar arquivos gerados

```bash
make clean
```

Remove os diretórios e executáveis gerados durante a compilação.

**Observação:** para o fluxo normal de entrega, utilize `make` e, em seguida, `make run`. Não é necessário executar comandos CMake manualmente.

## 📄 Modo em lote (*headless*)  

Além da interface gráfica, o projeto possui um executável independente para processar comandos a partir de um arquivo de entrada, sem abrir uma janela gráfica.

Para compilar e executar o exemplo disponibilizado:

```bash
make run-lote
```

O programa utiliza `exemplos/entrada.txt` como arquivo de entrada e grava o relatório em `saida.txt`.

---

## 👥 Equipe  

**Universidade Federal de Viçosa — UFV**  
**Curso:** Ciência da Computação  
**Disciplina:** Programação II — INF 112  
**Professor:** Júlio Reis

| Integrante | Matrícula |
|---|---:|
| Artur Castro | 124672 |
| Fábio Ferreira | 124692 |
| Ruan Rodriguez | 124696 |
| Renan Gabriel | 124674 |
| Rhyan Lelis | 121174 |

---

<div align="center">

**Universidade Federal de Viçosa · Ciência da Computação**

*Projeto desenvolvido para a disciplina Programação II — INF 112.*

![UFV](https://img.shields.io/badge/UFV-Universidade%20Federal%20de%20Vi%C3%A7osa-174A7E?style=for-the-badge) ![C++](https://img.shields.io/badge/Desenvolvido%20em-C%2B%2B17-00599C?style=for-the-badge)

</div>
