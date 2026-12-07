#pragma once
#include "Comida.h"
#include "DetectorFace.h"
#include "Recorde.h"
#include <opencv2/videoio.hpp>
#include <chrono>
#include <filesystem>
#include <optional>
#include <random>
#include <string>


class Jogo {
public:
    explicit Jogo(const std::string& caminhoExecutavel);
    int executar();
private:
    enum class Estado { Menu, Partida, Resultado };
    static constexpr int LARGURA = 960;
    static constexpr int ALTURA = 540;
    static constexpr int DURACAO = 60;

    std::filesystem::path assets_;
    std::filesystem::path somAcerto_;
    std::filesystem::path somFim_;
    DetectorFace detector_;
    Comida comida_;
    Recorde recorde_;
    cv::VideoCapture camera_;
    std::mt19937 aleatorio_;
    Estado estado_ = Estado::Menu;
    std::chrono::steady_clock::time_point inicio_;
    int pontos_ = 0;
    int recordeAnterior_ = 0;
    bool novoRecorde_ = false;

    bool abrirCamera();
    void iniciar();
    int tempoRestante() const;
    void atualizar(const std::optional<cv::Rect>& face);
    void encerrarPartida();
    void desenharMenu(cv::Mat& frame) const;
    void desenharPartida(cv::Mat& frame, const std::optional<cv::Rect>& face) const;
    void desenharResultado(cv::Mat& frame) const;
    void desenharErroCamera(cv::Mat& frame) const;
    void teclaPressionada(int tecla, bool& sair);
};
