#pragma once
#include <opencv2/core.hpp>
#include <filesystem>
#include <optional>
#include <random>
#include <vector>


class Comida {
public:
    bool carregar(const std::filesystem::path& pasta);
    bool sortear(const cv::Size& tela, const cv::Rect& face, std::mt19937& sorteador);
    bool tocadaPeloRosto(const cv::Rect& face) const;
    void desenhar(cv::Mat& quadro) const;
    bool visivel() const { return visivel_; }
    void esconder() { visivel_ = false; }
private:
    static constexpr int TAMANHO = 66;
    std::vector<cv::Mat> imagens_;
    cv::Rect posicao_;
    int indiceImagem_ = -1;
    bool visivel_ = false;
};
