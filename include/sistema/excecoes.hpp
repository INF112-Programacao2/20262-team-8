#ifndef EXCECOES_SISTEMA_HPP
#define EXCECOES_SISTEMA_HPP

#include <stdexcept>
#include <string>

//varios casos de tratamento de exceção;

class ErroSistema : public std::runtime_error {
public:
    explicit ErroSistema(const std::string& mensagem) : std::runtime_error(mensagem) {}
};

class ErroValidacao : public ErroSistema {
public:
    explicit ErroValidacao(const std::string& mensagem) : ErroSistema(mensagem) {}
};

class ErroNaoEncontrado : public ErroSistema {
public:
    explicit ErroNaoEncontrado(const std::string& mensagem) : ErroSistema(mensagem) {}
};

class ErroConflito : public ErroSistema {
public:
    explicit ErroConflito(const std::string& mensagem) : ErroSistema(mensagem) {}
};

class ErroEstadoInvalido : public ErroSistema {
public:
    explicit ErroEstadoInvalido(const std::string& mensagem) : ErroSistema(mensagem) {}
};

class ErroLimite : public ErroSistema {
public:
    explicit ErroLimite(const std::string& mensagem) : ErroSistema(mensagem) {}
};

class ErroConfiguracao : public ErroSistema {
public:
    explicit ErroConfiguracao(const std::string& mensagem) : ErroSistema(mensagem) {}
};

class ErroEntradaLote : public ErroSistema {
public:
    explicit ErroEntradaLote(const std::string& mensagem) : ErroSistema(mensagem) {}
};

#endif
