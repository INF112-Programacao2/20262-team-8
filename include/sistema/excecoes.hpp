#ifndef EXCECOES_SISTEMA_HPP
#define EXCECOES_SISTEMA_HPP

#include <stdexcept>
#include <string>
// Classe base para exceções do sistema
class ErroSistema : public std::runtime_error {
public:
    explicit ErroSistema(const std::string& mensagem) : std::runtime_error(mensagem) {}
};
// Classe para exceções de validação de dados
class ErroValidacao : public ErroSistema {
public:
    explicit ErroValidacao(const std::string& mensagem) : ErroSistema(mensagem) {}
};
// Classe para exceções de não encontrado
class ErroNaoEncontrado : public ErroSistema {
public:
    explicit ErroNaoEncontrado(const std::string& mensagem) : ErroSistema(mensagem) {}
};
// Classe para exceções de conflito
class ErroConflito : public ErroSistema {
public:
    explicit ErroConflito(const std::string& mensagem) : ErroSistema(mensagem) {}
};
// Classe para exceções de estado inválido
class ErroEstadoInvalido : public ErroSistema {
public:
    explicit ErroEstadoInvalido(const std::string& mensagem) : ErroSistema(mensagem) {}
};
// Classe para exceções de limite excedido
class ErroLimite : public ErroSistema {
public:
    explicit ErroLimite(const std::string& mensagem) : ErroSistema(mensagem) {}
};
// Classe para exceções de configuração
class ErroConfiguracao : public ErroSistema {
public:
    explicit ErroConfiguracao(const std::string& mensagem) : ErroSistema(mensagem) {}
};
// Classe para exceções de entrada de lote
class ErroEntradaLote : public ErroSistema {
public:
    explicit ErroEntradaLote(const std::string& mensagem) : ErroSistema(mensagem) {}
};

#endif
