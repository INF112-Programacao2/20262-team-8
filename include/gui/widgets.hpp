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
