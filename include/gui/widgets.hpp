#ifndef WIDGETS_HPP
#define WIDGETS_HPP

// Pequeno conjunto de widgets em SFML 3: Button, TextField, Checkbox e ListView.
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <string>
#include <algorithm>

namespace ui {

// Retângulo simples: posição (x, y), largura (w) e altura (h).

struct Box {
    float x, y, w, h;
    bool contem(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    bool contem(sf::Vector2i p) const { return contem(float(p.x), float(p.y)); }
};

// ---------------------------------------------------------------- cores ----
namespace cor {
// Identidade visual inspirada no PlayStation: azul vibrante sobre azul-marinho.
const sf::Color fundo(7, 16, 32);            // fundo azul-marinho profundo
const sf::Color lateral(4, 12, 26);          // navegação mais escura
const sf::Color painel(13, 34, 65);           // cartões azul-marinho
const sf::Color campo(9, 25, 48);             // campos de entrada
const sf::Color borda(39, 75, 119);           // bordas azuladas discretas
const sf::Color texto(244, 248, 255);         // texto principal
const sf::Color textoFraco(169, 192, 221);    // texto secundário
const sf::Color destaque(0, 112, 209);        // azul PlayStation
const sf::Color destaqueHover(35, 145, 235);  // azul mais claro ao passar o mouse
const sf::Color perigo(205, 80, 80);
const sf::Color perigoHover(228, 104, 104);
const sf::Color aviso(196, 130, 30);
const sf::Color avisoHover(222, 154, 48);
const sf::Color selecao(18, 66, 119);         // seleção azul
const sf::Color linhaPar(10, 27, 51);
const sf::Color ok(65, 165, 255);             // azul claro para estados positivos
const sf::Color erro(255, 130, 130);
}  // namespace cor

// ---------------------------------------------------------------- fonte ----
// Pasta onde esta o executavel (com a barra no final). O main preenche isso;
// serve para achar assets/fonte.ttf mesmo quando o programa roda de outra pasta.
inline std::string& pastaBase() {
    static std::string p;
    return p;
}

// Tenta carregar uma fonte do sistema (Windows, Linux ou Mac).
// Se nenhuma existir, usa a fonte que acompanha o projeto: assets/fonte.ttf.
inline sf::Font& fonte(bool* carregada = nullptr) {
    static sf::Font f;
    static bool ok = false;
    static bool tentou = false;
    if (!tentou) {
        tentou = true;
        const std::string candidatas[] = {
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/System/Library/Fonts/Supplemental/Arial.ttf",
            pastaBase() + "assets/fonte.ttf",
            "assets/fonte.ttf"};
        int total = 7;
        // Esconde as mensagens de erro das fontes que não existem no computador.
        auto* saidaAntiga = sf::err().rdbuf(nullptr);
        for (int i = 0; i < total && !ok; i++) {
            if (f.openFromFile(candidatas[i])) {
                ok = true;
            }
        }
        sf::err().rdbuf(saidaAntiga);
    }
    if (carregada != nullptr) {
        *carregada = ok;
    }
    return f;
}

// ------------------------------------------------------------- utilidades ----
// Converte std::string (UTF-8) para o tipo de texto da SFML, que entende acentos.
inline sf::String sfStr(const std::string& s) { return sf::String::fromUtf8(s.begin(), s.end()); }

inline std::string utf8(const sf::String& s) {
    auto u = s.toUtf8();
    return std::string(u.begin(), u.end());
}

inline sf::Text criarTexto(const sf::String& s, unsigned tam, bool negrito = false) {
    sf::Text t(fonte(), s, tam);
    if (negrito) {
        t.setStyle(sf::Text::Bold);
    }
    return t;
}

inline float largura(const sf::String& s, unsigned tam) {
    return criarTexto(s, tam).getLocalBounds().size.x;
}

// Corta o texto com "..." se ele não couber na largura máxima.
inline sf::String ajustar(sf::String s, unsigned tam, float maxW) {
    if (largura(s, tam) <= maxW) {
        return s;
    }
    while (s.getSize() > 0 && largura(s + "...", tam) > maxW) {
        s.erase(s.getSize() - 1);
    }
    return s + "...";
}

inline void texto(sf::RenderTarget& alvo, const std::string& s, unsigned tam, float x, float y,
                  sf::Color c = cor::texto, bool negrito = false) {
    sf::Text t = criarTexto(sfStr(s), tam, negrito);
    t.setFillColor(c);
    t.setPosition({x, y});
    alvo.draw(t);
}

// Retângulo com cantos suaves, desenhado com primitivas nativas da SFML.
// Não depende de bibliotecas adicionais nem de texturas externas.
inline void retangulo(sf::RenderTarget& alvo, Box r, sf::Color preenchimento,
                      sf::Color borda = sf::Color::Transparent, float espessura = 0) {
    if (r.w <= 0.f || r.h <= 0.f) return;

    // Desenha um retângulo arredondado preenchido usando apenas primitivas SFML.
    // A borda é construída como uma segunda forma menor por dentro. Isso evita
    // usar OutlineThickness em círculos completos, que deixava quatro bolinhas
    // visíveis nos cantos de todos os componentes.
    auto desenharArredondado = [&](Box area, sf::Color corForma) {
        if (area.w <= 0.f || area.h <= 0.f) return;
        const float raio = std::min(9.f, std::min(area.w, area.h) * 0.22f);

        if (raio < 1.5f) {
            sf::RectangleShape forma({area.w, area.h});
            forma.setPosition({area.x, area.y});
            forma.setFillColor(corForma);
            alvo.draw(forma);
            return;
        }

        sf::RectangleShape centro({area.w - 2.f * raio, area.h});
        centro.setPosition({area.x + raio, area.y});
        centro.setFillColor(corForma);
        alvo.draw(centro);

        sf::RectangleShape meio({area.w, area.h - 2.f * raio});
        meio.setPosition({area.x, area.y + raio});
        meio.setFillColor(corForma);
        alvo.draw(meio);

        const sf::Vector2f cantos[] = {
            {area.x, area.y},
            {area.x + area.w - 2.f * raio, area.y},
            {area.x, area.y + area.h - 2.f * raio},
            {area.x + area.w - 2.f * raio, area.y + area.h - 2.f * raio}
        };
        for (const auto& pos : cantos) {
            sf::CircleShape canto(raio);
            canto.setPosition(pos);
            canto.setFillColor(corForma);
            alvo.draw(canto);
        }
    };

    const float esp = std::max(0.f, std::min(espessura, std::min(r.w, r.h) * 0.25f));
    if (esp <= 0.f || borda == sf::Color::Transparent) {
        desenharArredondado(r, preenchimento);
        return;
    }

    // Primeiro a silhueta externa na cor da borda; depois o interior menor.
    desenharArredondado(r, borda);
    Box interior{r.x + esp, r.y + esp, r.w - 2.f * esp, r.h - 2.f * esp};
    desenharArredondado(interior, preenchimento);
}

// ---------------------------------------------------------------- Button ----

class Button {
public:
    Button(Box r, std::string rotulo, sf::Color c = cor::destaque,
           sf::Color h = cor::destaqueHover)
        : r_(r), rotulo_(rotulo), c_(c), h_(h), hover_(false), marcado_(false) {}

    void setMarcado(bool m) { marcado_ = m; }
    void setRotulo(const std::string& rotulo) { rotulo_ = rotulo; }

    // Retorna true se o botão foi clicado neste evento.
    bool clique(const sf::Event& e) {
        if (const auto* mv = e.getIf<sf::Event::MouseMoved>()) {
            hover_ = r_.contem(mv->position);
        }
        if (const auto* p = e.getIf<sf::Event::MouseButtonPressed>()) {
            return p->button == sf::Mouse::Button::Left && r_.contem(p->position);
        }
        return false;
    }

    void desenhar(sf::RenderTarget& alvo) const {
        sf::Color preenchimento = c_;
        if (marcado_) {
            preenchimento = cor::selecao;
        } else if (hover_) {
            preenchimento = h_;
        }
        // Sombra curta para dar profundidade sem pesar a interface.
        retangulo(alvo, {r_.x, r_.y + 2.f, r_.w, r_.h}, sf::Color(0, 4, 14, 125));
        retangulo(alvo, r_, preenchimento, cor::borda, 1);

        sf::Text t = criarTexto(ajustar(sfStr(rotulo_), 16, r_.w - 16), 16, true);
        sf::FloatRect b = t.getLocalBounds();
        t.setPosition({r_.x + (r_.w - b.size.x) / 2 - b.position.x,
                       r_.y + (r_.h - b.size.y) / 2 - b.position.y});
        const bool botaoClaro = preenchimento == cor::destaque ||
                                preenchimento == cor::destaqueHover;
        t.setFillColor(botaoClaro ? sf::Color(255, 255, 255) : cor::texto);
        alvo.draw(t);
    }

private:
    Box r_;
    std::string rotulo_;
    sf::Color c_, h_;
    bool hover_, marcado_;
};

// ------------------------------------------------------------- TextField ----

class TextField {
public:
    enum class Filtro { Livre, Inteiro, Decimal, Data };

    TextField(Box r, std::string dica, Filtro f = Filtro::Livre, int max = 60)
        : r_(r), dica_(dica), filtro_(f), max_(max), focado_(false) {}

    // Retorna true quando o usuário aperta Enter com o campo focado.
    bool tratar(const sf::Event& e) {
        if (const auto* p = e.getIf<sf::Event::MouseButtonPressed>()) {
            if (p->button == sf::Mouse::Button::Left) {
                focado_ = r_.contem(p->position);
            }
        } else if (focado_) {
            if (const auto* t = e.getIf<sf::Event::TextEntered>()) {
                char32_t c = t->unicode;
                if (c == 8) {  // Backspace
                    if (filtro_ == Filtro::Data) {
                        sf::String digitos;
                        for (std::size_t i = 0; i < txt_.getSize(); ++i) {
                            char32_t atual = txt_[i];
                            if (atual >= U'0' && atual <= U'9') digitos += atual;
                        }
                        if (!digitos.isEmpty()) digitos.erase(digitos.getSize() - 1);
                        formatarData(digitos);
                    } else if (!txt_.isEmpty()) {
                        txt_.erase(txt_.getSize() - 1);
                    }
                } else if (c == 13) {  // Enter
                    return true;
                } else {
                    inserir(c);
                }
            }
        }
        return false;
    }

    std::string valor() const { return utf8(txt_); }
    void definir(const std::string& s) {
        txt_ = sfStr(s);
        if (filtro_ == Filtro::Data) {
            sf::String digitos;
            for (std::size_t i = 0; i < txt_.getSize(); ++i) {
                char32_t atual = txt_[i];
                if (atual >= U'0' && atual <= U'9') digitos += atual;
            }
            formatarData(digitos);
        }
    }
    void limpar() { txt_.clear(); }
    void focar(bool f) { focado_ = f; }
    bool focado() const { return focado_; }

    void desenhar(sf::RenderTarget& alvo, const sf::Clock& relogio) const {
        retangulo(alvo, r_, cor::campo, focado_ ? cor::destaque : cor::borda, 2);
        float larguraMax = r_.w - 20;
        if (txt_.isEmpty() && !focado_) {
            texto(alvo, dica_, 16, r_.x + 10, r_.y + 8, cor::textoFraco);
            return;
        }
        sf::String s = txt_;
        while (s.getSize() > 0 && largura(s, 16) > larguraMax) {
            s.erase(0);  // se não couber, mostra só o final
        }
        sf::Text t = criarTexto(s, 16);
        t.setFillColor(cor::texto);
        t.setPosition({r_.x + 10, r_.y + 8});
        alvo.draw(t);

        // Cursor piscando
        if (focado_ && (relogio.getElapsedTime().asMilliseconds() / 500) % 2 == 0) {
            retangulo(alvo, {r_.x + 11 + largura(s, 16), r_.y + 8, 2, 20}, cor::texto);
        }
    }

private:
    // Reconstrói o texto da data a partir dos algarismos. Isso evita que a
    // posição das barras dependa do tamanho atual da string durante a edição.
    void formatarData(const sf::String& digitos) {
        txt_.clear();
        for (std::size_t i = 0; i < digitos.getSize() && i < 8; ++i) {
            if (i == 2 || i == 4) txt_ += U'/';
            txt_ += digitos[i];
        }
    }

    void inserir(char32_t c) {
        if (c < 32 || c == 127) return;
        bool digito = (c >= U'0' && c <= U'9');

        if (filtro_ == Filtro::Data) {
            // Aceita somente algarismos e recria DD/MM/AAAA a cada tecla.
            if (!digito) return;
            sf::String digitos;
            for (std::size_t i = 0; i < txt_.getSize(); ++i) {
                char32_t atual = txt_[i];
                if (atual >= U'0' && atual <= U'9') digitos += atual;
            }
            if (digitos.getSize() >= 8) return;
            digitos += c;
            formatarData(digitos);
            return;
        }

        if (static_cast<int>(txt_.getSize()) >= max_) return;
        if (filtro_ == Filtro::Inteiro && !digito) return;
        if (filtro_ == Filtro::Decimal && !digito && c != U'.' && c != U',') return;
        txt_ += sf::String(c);
    }

    Box r_;
    sf::String txt_;
    std::string dica_;
    Filtro filtro_;
    int max_;
    bool focado_;
};

// -------------------------------------------------------------- Checkbox ----
// Com radio = true desenha uma bolinha (escolha única); senão, um quadradinho.

class Checkbox {
public:
    Checkbox(sf::Vector2f pos, std::string rotulo, bool radio = false, float largura = 290)
        : marcado(false), pos_(pos), rotulo_(rotulo), radio_(radio), largura_(largura) {}

    bool clique(const sf::Event& e) const {
        if (const auto* p = e.getIf<sf::Event::MouseButtonPressed>()) {
            Box area = {pos_.x, pos_.y, largura_, 22};
            return p->button == sf::Mouse::Button::Left && area.contem(p->position);
        }
        return false;
    }

    bool marcado;

    void desenhar(sf::RenderTarget& alvo) const {
        sf::Color corBorda = marcado ? cor::destaque : cor::borda;
        if (radio_) {
            sf::CircleShape c(9);
            c.setPosition({pos_.x, pos_.y + 1});
            c.setFillColor(cor::campo);
            c.setOutlineColor(corBorda);
            c.setOutlineThickness(-2);
            alvo.draw(c);
            if (marcado) {
                sf::CircleShape miolo(5);
                miolo.setPosition({pos_.x + 4, pos_.y + 5});
                miolo.setFillColor(cor::destaque);
                alvo.draw(miolo);
            }
        } else {
            retangulo(alvo, {pos_.x, pos_.y + 1, 18, 18}, cor::campo, corBorda, 2);
            if (marcado) {
                retangulo(alvo, {pos_.x + 5, pos_.y + 6, 8, 8}, cor::destaque);
            }
        }
        texto(alvo, rotulo_, 15, pos_.x + 28, pos_.y, cor::texto);
    }

private:
    sf::Vector2f pos_;
    std::string rotulo_;
    bool radio_;
    float largura_;
};

// -------------------------------------------------------------- ListView ----
const float ALTURA_LINHA = 30.f;


// Lista com rolagem. Para preencher: comecar(), adicionar(...) várias vezes, terminar().

class ListView {
public:
    static const int MAX = 500;

    ListView(Box r, std::string vazio = "Nenhum item.")
        : r_(r), vazio_(vazio), qtd_(0), sel_(-1), topo_(0), idAntigo_(-1) {}

    void comecar() {
        idAntigo_ = selecionadoId();  // para manter a seleção depois de atualizar
        qtd_ = 0;
    }

    void adicionar(const std::string& linha, int id) {
        if (qtd_ < MAX) {
            linhas_[qtd_] = linha;
            ids_[qtd_] = id;
            qtd_++;
        }
    }

    void terminar() {
        sel_ = -1;
        for (int i = 0; i < qtd_; i++) {
            if (ids_[i] == idAntigo_) {
                sel_ = i;
            }
        }
        limitarTopo();
    }

    // ID do item selecionado, ou -1 se não houver seleção.
    int selecionadoId() const {
        if (sel_ >= 0 && sel_ < qtd_) {
            return ids_[sel_];
        }
        return -1;
    }

    void limparSelecao() {
        sel_ = -1;
        idAntigo_ = -1;
        topo_ = 0;
    }

    void definirArea(Box area) {
        r_ = area;
        limitarTopo();
    }

    void selecionarId(int id) {
        sel_ = -1;
        idAntigo_ = id;
        for (int i = 0; i < qtd_; ++i) {
            if (ids_[i] == id) { sel_ = i; break; }
        }
    }

    // Modo vitrine: cartões em duas colunas, com rolagem vertical.
    void tratarCartoes(const sf::Event& e) {
        const float alturaCartao = 136.f;
        const float espacamento = 14.f;
        const float passo = alturaCartao + espacamento;
        const int colunas = 2;
        const int linhasVisiveis = std::max(1, int((r_.h + espacamento) / passo));
        if (const auto* p = e.getIf<sf::Event::MouseButtonPressed>()) {
            if (p->button == sf::Mouse::Button::Left && r_.contem(p->position)) {
                const float larguraCartao = (r_.w - espacamento) / 2.f;
                int coluna = int((float(p->position.x) - r_.x) / (larguraCartao + espacamento));
                int linha = int((float(p->position.y) - r_.y) / passo);
                float inicioCartao = r_.x + coluna * (larguraCartao + espacamento);
                bool dentroDaColuna = coluna >= 0 && coluna < colunas &&
                    float(p->position.x) >= inicioCartao &&
                    float(p->position.x) < inicioCartao + larguraCartao;
                if (!dentroDaColuna || linha < 0 || linha >= linhasVisiveis) {
                    sel_ = -1;
                } else {
                    int indice = (topo_ + linha) * colunas + coluna;
                    sel_ = (indice >= 0 && indice < qtd_) ? indice : -1;
                }
            }
        } else if (const auto* w = e.getIf<sf::Event::MouseWheelScrolled>()) {
            if (r_.contem(w->position)) {
                topo_ -= int(w->delta * 2);
                int totalLinhas = (qtd_ + colunas - 1) / colunas;
                int maximo = totalLinhas - linhasVisiveis;
                if (maximo < 0) maximo = 0;
                if (topo_ < 0) topo_ = 0;
                if (topo_ > maximo) topo_ = maximo;
            }
        }
    }

    void desenharCartoes(sf::RenderTarget& alvo) const {
        retangulo(alvo, r_, cor::fundo, cor::borda, 1);
        if (qtd_ == 0) {
            texto(alvo, vazio_, 16, r_.x + 16, r_.y + 16, cor::textoFraco);
            return;
        }
        const float alturaCartao = 136.f;
        const float espacamento = 14.f;
        const float passo = alturaCartao + espacamento;
        const float larguraCartao = (r_.w - espacamento) / 2.f;
        const int linhasVisiveis = std::max(1, int((r_.h + espacamento) / passo));
        for (int linha = 0; linha < linhasVisiveis; ++linha) {
            for (int coluna = 0; coluna < 2; ++coluna) {
                int indice = (topo_ + linha) * 2 + coluna;
                if (indice >= qtd_) continue;
                float x = r_.x + coluna * (larguraCartao + espacamento);
                float y = r_.y + linha * passo;
                sf::Color fundo = (indice == sel_) ? cor::selecao : cor::painel;
                retangulo(alvo, {x, y + 3.f, larguraCartao, alturaCartao}, sf::Color(0, 4, 14, 105));
                retangulo(alvo, {x, y, larguraCartao, alturaCartao}, fundo,
                          indice == sel_ ? cor::destaque : cor::borda, indice == sel_ ? 2.f : 1.f);
                std::string conteudo = linhas_[indice];
                std::size_t p1 = conteudo.find('\n');
                std::string titulo = p1 == std::string::npos ? conteudo : conteudo.substr(0, p1);
                texto(alvo, utf8(ajustar(sfStr(titulo), 17, larguraCartao - 28)),
                      17, x + 14, y + 12, cor::texto, true);
                if (p1 != std::string::npos) {
                    std::string resto = conteudo.substr(p1 + 1);
                    std::size_t pos = 0;
                    int linhaTexto = 0;
                    while (pos <= resto.size() && linhaTexto < 4) {
                        std::size_t fim = resto.find('\n', pos);
                        std::string trecho = fim == std::string::npos ? resto.substr(pos) : resto.substr(pos, fim - pos);
                        texto(alvo, utf8(ajustar(sfStr(trecho), 13, larguraCartao - 28)),
                              13, x + 14, y + 43 + linhaTexto * 22, cor::textoFraco);
                        if (fim == std::string::npos) break;
                        pos = fim + 1;
                        ++linhaTexto;
                    }
                }
            }
        }
        int totalLinhas = (qtd_ + 1) / 2;
        if (totalLinhas > linhasVisiveis) {
            float altura = r_.h * float(linhasVisiveis) / float(totalLinhas);
            float y = r_.y + (r_.h - altura) * float(topo_) / float(totalLinhas - linhasVisiveis);
            retangulo(alvo, {r_.x + r_.w - 5, y, 4, altura}, cor::destaque);
        }
    }

    void tratar(const sf::Event& e) {
        if (const auto* p = e.getIf<sf::Event::MouseButtonPressed>()) {
            if (p->button == sf::Mouse::Button::Left && r_.contem(p->position)) {
                int indice = topo_ + int((float(p->position.y) - r_.y) / ALTURA_LINHA);
                if (indice >= 0 && indice < qtd_) {
                    sel_ = indice;
                } else {
                    sel_ = -1;
                }
            }
        } else if (const auto* w = e.getIf<sf::Event::MouseWheelScrolled>()) {
            if (r_.contem(w->position)) {
                topo_ = topo_ - int(w->delta * 2);
                limitarTopo();
            }
        }
    }

    void desenhar(sf::RenderTarget& alvo) const {
        retangulo(alvo, r_, cor::campo, cor::borda, 1);
        if (qtd_ == 0) {
            texto(alvo, vazio_, 15, r_.x + 14, r_.y + 12, cor::textoFraco);
            return;
        }

        int visiveis = linhasVisiveis();
        for (int i = 0; i < visiveis && topo_ + i < qtd_; i++) {
            int indice = topo_ + i;
            float y = r_.y + float(i) * ALTURA_LINHA;

            sf::Color fundoLinha = cor::campo;
            if (indice == sel_) {
                fundoLinha = cor::selecao;
            } else if (indice % 2 == 1) {
                fundoLinha = cor::linhaPar;
            }
            retangulo(alvo, {r_.x + 1, y, r_.w - 2, ALTURA_LINHA}, fundoLinha);

            sf::Text t = criarTexto(ajustar(sfStr(linhas_[indice]), 15, r_.w - 34), 15);
            t.setFillColor(cor::texto);
            t.setPosition({r_.x + 12, y + 5});
            alvo.draw(t);
        }

        // Barra de rolagem (só aparece se houver mais linhas do que cabem)
        if (qtd_ > visiveis) {
            float altura = r_.h * float(visiveis) / float(qtd_);
            float y = r_.y + (r_.h - altura) * float(topo_) / float(qtd_ - visiveis);
            retangulo(alvo, {r_.x + r_.w - 8, y, 6, altura}, cor::borda);
        }
    }

private:
    int linhasVisiveis() const { return int(r_.h / ALTURA_LINHA); }

    void limitarTopo() {
        int maximo = qtd_ - linhasVisiveis();
        if (maximo < 0) {
            maximo = 0;
        }
        if (topo_ > maximo) {
            topo_ = maximo;
        }
        if (topo_ < 0) {
            topo_ = 0;
        }
    }

    Box r_;
    std::string vazio_;
    std::string linhas_[MAX];
    int ids_[MAX];
    int qtd_;
    int sel_;
    int topo_;
    int idAntigo_;
};

}  // namespace ui

#endif
