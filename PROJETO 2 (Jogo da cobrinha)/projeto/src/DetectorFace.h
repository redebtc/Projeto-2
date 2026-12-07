#pragma once
#include <opencv2/core.hpp>
#include <opencv2/objdetect/face.hpp>
#include <optional>
#include <string>



class DetectorFace {
public:
    bool carregar(const std::string& caminhoModelo);
    std::optional<cv::Rect> detectar(const cv::Mat& quadro);

private:
    cv::Ptr<cv::FaceDetectorYN> detector_;
};
