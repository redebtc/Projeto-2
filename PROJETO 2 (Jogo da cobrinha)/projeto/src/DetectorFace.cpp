#include "DetectorFace.h"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <iostream>

bool DetectorFace::carregar(const std::string& caminhoModelo) {
    try {
        
        detector_ = cv::FaceDetectorYN::create(
            caminhoModelo, "", cv::Size(320, 320), 0.65f, 0.3f, 500);
        return !detector_.empty();
    } catch (const cv::Exception& erro) {
        std::cerr << "Erro ao carregar o modelo YuNet: " << erro.what() << '\n';
        detector_.release();
        return false;
    }
}

std::optional<cv::Rect> DetectorFace::detectar(const cv::Mat& quadro) {
    if (detector_.empty() || quadro.empty()) return std::nullopt;

    
    constexpr int TAMANHO = 320;
    const double escala = std::min((double)TAMANHO / quadro.cols,
                                   (double)TAMANHO / quadro.rows);
    const cv::Size dimensoes(std::max(1, cvRound(quadro.cols * escala)),
                              std::max(1, cvRound(quadro.rows * escala)));
    cv::Mat pequena;
    cv::resize(quadro, pequena, dimensoes, 0, 0, cv::INTER_AREA);
    cv::Mat entrada(TAMANHO, TAMANHO, CV_8UC3, cv::Scalar(0, 0, 0));
    pequena.copyTo(entrada(cv::Rect(0, 0, pequena.cols, pequena.rows)));

    cv::Mat faces;
    detector_->detect(entrada, faces);
    if (faces.empty()) return std::nullopt;

    
    int indiceMaior = 0;
    float maiorArea = 0.0f;
    for (int i = 0; i < faces.rows; ++i) {
        const float area = faces.at<float>(i, 2) * faces.at<float>(i, 3);
        if (area > maiorArea) {
            maiorArea = area;
            indiceMaior = i;
        }
    }

    const int x = cvRound(faces.at<float>(indiceMaior, 0) / escala);
    const int y = cvRound(faces.at<float>(indiceMaior, 1) / escala);
    const int w = cvRound(faces.at<float>(indiceMaior, 2) / escala);
    const int h = cvRound(faces.at<float>(indiceMaior, 3) / escala);
    cv::Rect rosto(x, y, w, h);
    rosto &= cv::Rect(0, 0, quadro.cols, quadro.rows);
    if (rosto.empty()) return std::nullopt;
    return rosto;
}
