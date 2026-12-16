// Papel: monta uma lista de desenho (desenho::Lista) com formas simples e texto, em unidades da
// tela de 412. É o kit de desenho das telas; o rosto continua na Cena do motor Nebulosa.
#pragma once
#include <cstdint>

#include "desenho.h"

namespace telas {

class Papel {
public:
    void limpar(desenho::Cor fundo);
    void disco(float x, float y, float raio, desenho::Cor cor, float alfa = 1.f);
    void anel(float x, float y, float raio, float largura, desenho::Cor cor, float alfa = 1.f);
    // Arco de a0 a a1 graus (0 = direita, 90 = embaixo).
    void arco(float x, float y, float raio, float a0, float a1, float largura, desenho::Cor cor, float alfa = 1.f);
    void risco(float x0, float y0, float x1, float y1, float largura, desenho::Cor cor, float alfa = 1.f);
    // Texto centralizado em x; `y` é o meio das letras maiúsculas e `altura` o tamanho delas.
    // Minúsculas viram maiúsculas. Tem números, - . : / e os acentos do português (UTF-8).
    void texto(const char* t, float x, float y, float altura, desenho::Cor cor, float alfa = 1.f);
    void poligono(const desenho::Ponto* pontos, int n, desenho::Cor cor, float alfa = 1.f);
    // Um desenho de riscos, no formato das letras (papel.cpp), centralizado em (x, y).
    void simbolo(const char* riscos, float x, float y, float altura, desenho::Cor cor, float alfa = 1.f);
    static float largura_do_texto(const char* t, float altura);

    desenho::Lista lista() const { return {contornos_, caminhos_, formas_, n_formas_}; }
    desenho::Cor fundo() const { return fundo_; }
    bool estourou() const { return estourou_; }
    // A maior distância do centro a que o desenho chega (o teste confere que nada sai do vidro).
    float alcance() const;

private:
    static constexpr int MAX_PONTOS = 8192, MAX_CONTORNOS = 512, MAX_CAMINHOS = 128, MAX_FORMAS = 96;
    void ponto(float x, float y);
    void fechar_contorno(bool fechado);
    void riscar(const char* riscos, float x, float topo, float escala);
    int fechar_caminho();
    void preencher(int caminho, desenho::Cor cor, float alfa);
    void tracar(int caminho, float largura, desenho::Cor cor, float alfa);

    desenho::Ponto pontos_[MAX_PONTOS];
    desenho::Contorno contornos_[MAX_CONTORNOS];
    desenho::Caminho caminhos_[MAX_CAMINHOS];
    desenho::Forma formas_[MAX_FORMAS];
    int n_pontos_ = 0, n_contornos_ = 0, n_caminhos_ = 0, n_formas_ = 0;
    int ini_contorno_ = 0, ini_caminho_ = 0;
    bool estourou_ = false;
    desenho::Cor fundo_{0, 0, 0};
};

}  // namespace telas
