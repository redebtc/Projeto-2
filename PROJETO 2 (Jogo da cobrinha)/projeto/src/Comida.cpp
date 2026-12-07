#include "Comida.h"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <cmath>

bool Comida::carregar(const std::filesystem::path& pasta) {
    imagens_.clear();
    
    for (const auto& nome : {"laranja.png", "maca.png", "banana.png", "morango.png"}) {
        cv::Mat img = cv::imread((pasta / nome).string(), cv::IMREAD_UNCHANGED);
        if (img.empty() || img.channels() != 4) {
            std::cerr << "ERRO: PNG transparente ausente ou invalido: " << nome << '\n';
            return false;
        }
        cv::resize(img, img, cv::Size(TAMANHO, TAMANHO), 0, 0, cv::INTER_AREA);
        imagens_.push_back(img);
    }
    return true;
}

bool Comida::sortear(const cv::Size& tela, const cv::Rect& face,
                    std::mt19937& sorteador) {
    visivel_ = false;
    const int esquerda = 14, direita = tela.width - TAMANHO - 14;
    const int cima = 110, baixo = tela.height - TAMANHO - 18;
    if (esquerda > direita || cima > baixo || imagens_.empty()) return false;
    std::uniform_int_distribution<int> sorteioX(esquerda, direita);
    std::uniform_int_distribution<int> sorteioY(cima, baixo);

   
    const cv::Rect rostoComMargem(face.x - 12, face.y - 12,
                                 face.width + 24, face.height + 24);
    for (int tent = 0; tent < 180; ++tent) {
        cv::Rect candidato(sorteioX(sorteador), sorteioY(sorteador), TAMANHO, TAMANHO);
        if ((candidato & rostoComMargem).area() > 0) continue;
        if (indiceImagem_ >= 0) {
            cv::Point centroAntigo(posicao_.x + TAMANHO / 2, posicao_.y + TAMANHO / 2);
            cv::Point centroNovo(candidato.x + TAMANHO / 2, candidato.y + TAMANHO / 2);
            if (std::hypot((double)(centroNovo.x - centroAntigo.x),
                           (double)(centroNovo.y - centroAntigo.y)) < TAMANHO * 1.4) continue;
        }

        posicao_ = candidato;
       
        std::uniform_int_distribution<int> novaImagem(0, (int)imagens_.size() - 2);
        int indice = indiceImagem_ < 0 ? std::uniform_int_distribution<int>(0, (int)imagens_.size() - 1)(sorteador)
                                        : novaImagem(sorteador);
        if (indiceImagem_ >= 0 && indice >= indiceImagem_) ++indice;
        indiceImagem_ = indice;
        visivel_ = true;
        return true;
    }
    
    return false;
}

bool Comida::tocadaPeloRosto(const cv::Rect& face) const {
    if (!visivel_) return false;
   
    return (posicao_ & face).area() >= posicao_.area() / 3;
}

void Comida::desenhar(cv::Mat& quadro) const {
    if (!visivel_ || indiceImagem_ < 0) return;
    const cv::Mat& png = imagens_[indiceImagem_];
    if ((posicao_ & cv::Rect(0, 0, quadro.cols, quadro.rows)) != posicao_) return;
    cv::Mat destino = quadro(posicao_);

   
    for (int y = 0; y < png.rows; ++y) {
        const auto* entrada = png.ptr<cv::Vec4b>(y);
        auto* saida = destino.ptr<cv::Vec3b>(y);
        for (int x = 0; x < png.cols; ++x) {
            const float alfa = entrada[x][3] / 255.0f;
            for (int c = 0; c < 3; ++c) {
                saida[x][c] = cv::saturate_cast<unsigned char>(
                    entrada[x][c] * alfa + saida[x][c] * (1.0f - alfa));
            }
        }
    }
}
