#include "Jogo.h"
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

namespace {
    constexpr char TITULO[] = "Jogo da Serpente - OpenCV";
    
    std::filesystem::path encontrarAssets(const std::string& executavel) {
        namespace fs = std::filesystem;
        const fs::path pastaExe = fs::absolute(executavel).parent_path();
        for (const auto& pasta : {pastaExe / "assets", fs::current_path() / "assets",
                                  fs::current_path().parent_path() / "assets"}) {
            if (fs::exists(pasta / "modelos" / "face_detection_yunet_2026may.onnx"))
                return pasta;
        }
        return pastaExe / "assets";
    }

    
    void textoCentro(cv::Mat& frame, const std::string& texto, int y,
                     double escala, cv::Scalar cor, int espessura = 2) {
        int linhaBase = 0;
        cv::Size tam = cv::getTextSize(texto, cv::FONT_HERSHEY_SIMPLEX,
                                       escala, espessura, &linhaBase);
        cv::putText(frame, texto, cv::Point((frame.cols - tam.width) / 2, y),
                    cv::FONT_HERSHEY_SIMPLEX, escala, cor, espessura, cv::LINE_AA);
    }

    void escurecer(cv::Mat& frame) {
        cv::Mat preto(frame.size(), frame.type(), cv::Scalar(0, 0, 0));
        cv::addWeighted(frame, 0.30, preto, 0.70, 0.0, frame);
    }

    void tocarSom(const std::filesystem::path& arquivo) {
#ifdef _WIN32
        
        if (!PlaySoundA(arquivo.string().c_str(), nullptr,
                        SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) {
            std::cerr << "Nao foi possivel tocar: " << arquivo << '\n';
        }
#else
        (void)arquivo;
        std::cout << '\a' << std::flush;
#endif
    }
}

Jogo::Jogo(const std::string& caminhoExecutavel)
    : assets_(encontrarAssets(caminhoExecutavel)),
      somAcerto_(assets_ / "sons" / "acerto.wav"),
      somFim_(assets_ / "sons" / "fim.wav"),
      recorde_(std::filesystem::absolute(caminhoExecutavel).parent_path() / "recorde.txt"),
      aleatorio_(std::random_device{}()) {}

bool Jogo::abrirCamera() {
    camera_.release();
    if (!camera_.open(0, cv::CAP_ANY)) return false;
    camera_.set(cv::CAP_PROP_FRAME_WIDTH, LARGURA);
    camera_.set(cv::CAP_PROP_FRAME_HEIGHT, ALTURA);
    return true;
}

void Jogo::iniciar() {
    pontos_ = 0;
    recordeAnterior_ = recorde_.valor();
    novoRecorde_ = false;
    comida_.esconder();
    inicio_ = std::chrono::steady_clock::now();
    estado_ = Estado::Partida;
}

int Jogo::tempoRestante() const {
    const double segundos = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - inicio_).count();
    return std::max(0, (int)std::ceil(DURACAO - segundos));
}

void Jogo::atualizar(const std::optional<cv::Rect>& face) {
    if (tempoRestante() == 0) {
        encerrarPartida();
        return;
    }
    
    if (!comida_.visivel() && face) {
        comida_.sortear(cv::Size(LARGURA, ALTURA), *face, aleatorio_);
    }
    
    if (face && comida_.tocadaPeloRosto(*face)) {
        ++pontos_;
        tocarSom(somAcerto_);
        recorde_.atualizar(pontos_); 
        novoRecorde_ = recorde_.valor() > recordeAnterior_;
        comida_.esconder();
        comida_.sortear(cv::Size(LARGURA, ALTURA), *face, aleatorio_);
    }
}

void Jogo::encerrarPartida() {
    estado_ = Estado::Resultado;
    comida_.esconder();
    tocarSom(somFim_);
}

void Jogo::desenharMenu(cv::Mat& frame) const {
    escurecer(frame);
    textoCentro(frame, "JOGO DA SERPENTE", 135, 1.40, cv::Scalar(90, 230, 150), 3);
    textoCentro(frame, "Controle pelo rosto - OpenCV", 192, 0.75, cv::Scalar(235, 235, 235));
    textoCentro(frame, "Pegue comidas movendo a cabeca", 255, 0.78, cv::Scalar(240, 240, 240));
    textoCentro(frame, "Voce tem 60 segundos", 300, 0.76, cv::Scalar(220, 220, 220));
    textoCentro(frame, "ENTER ou J = JOGAR", 373, 0.93, cv::Scalar(95, 230, 255));
    textoCentro(frame, "Q = SAIR", 423, 0.76, cv::Scalar(225, 225, 225));
    textoCentro(frame, "RECORDE: " + std::to_string(recorde_.valor()), 488,
                0.90, cv::Scalar(150, 255, 160));
}

void Jogo::desenharPartida(cv::Mat& frame, const std::optional<cv::Rect>& face) const {
    comida_.desenhar(frame);
    if (face) {
        cv::rectangle(frame, *face, cv::Scalar(80, 235, 115), 2, cv::LINE_AA);
    }
    
    cv::rectangle(frame, cv::Rect(0, 0, LARGURA, 91),
                  cv::Scalar(34, 38, 41), cv::FILLED);
    cv::putText(frame, "PONTOS: " + std::to_string(pontos_), cv::Point(23, 43),
                cv::FONT_HERSHEY_SIMPLEX, 0.91, cv::Scalar(255, 255, 255), 2, cv::LINE_AA);
    cv::putText(frame, "RECORDE: " + std::to_string(recorde_.valor()), cv::Point(318, 43),
                cv::FONT_HERSHEY_SIMPLEX, 0.83, cv::Scalar(140, 250, 140), 2, cv::LINE_AA);
    cv::putText(frame, "TEMPO: " + std::to_string(tempoRestante()) + "s", cv::Point(710, 43),
                cv::FONT_HERSHEY_SIMPLEX, 0.82,
                tempoRestante() <= 10 ? cv::Scalar(90, 90, 255) : cv::Scalar(240, 240, 240),
                2, cv::LINE_AA);
    const int larguraBarra = std::clamp((int)(LARGURA * tempoRestante() / (double)DURACAO), 0, LARGURA);
    if (larguraBarra > 0) {
        cv::rectangle(frame, cv::Rect(0, 82, larguraBarra, 9),
                      cv::Scalar(80, 225, 115), cv::FILLED);
    }
    if (!face) {
        textoCentro(frame, "OLHE PARA A CAMERA: ROSTO NAO DETECTADO", 281,
                    0.63, cv::Scalar(90, 180, 255));
    } else if (!comida_.visivel()) {
        textoCentro(frame, "AFASTE UM POUCO O ROSTO DA CAMERA", 281,
                    0.63, cv::Scalar(90, 180, 255));
    }
    if (novoRecorde_) {
        textoCentro(frame, "NOVO RECORDE!", 127, 0.78, cv::Scalar(90, 255, 255));
    }
    const std::string estado = face ? "ROSTO DETECTADO" : "AGUARDANDO ROSTO";
    cv::putText(frame, estado, cv::Point(20, ALTURA - 44),
                cv::FONT_HERSHEY_SIMPLEX, 0.64,
                face ? cv::Scalar(100, 250, 130) : cv::Scalar(100, 180, 255), 2, cv::LINE_AA);
    cv::putText(frame, "M = MENU   |   Q = SAIR", cv::Point(20, ALTURA - 16),
                cv::FONT_HERSHEY_SIMPLEX, 0.58, cv::Scalar(240, 240, 240), 2, cv::LINE_AA);
}

void Jogo::desenharResultado(cv::Mat& frame) const {
    escurecer(frame);
    textoCentro(frame, "TEMPO ESGOTADO!", 151, 1.26, cv::Scalar(100, 225, 255), 3);
    textoCentro(frame, "SEUS PONTOS: " + std::to_string(pontos_), 232,
                1.03, cv::Scalar(255, 255, 255));
    textoCentro(frame, "RECORDE: " + std::to_string(recorde_.valor()), 289,
                0.92, cv::Scalar(140, 250, 160));
    if (novoRecorde_) textoCentro(frame, "PARABENS! NOVO RECORDE!", 342,
                                   0.72, cv::Scalar(95, 240, 255));
    textoCentro(frame, "ENTER ou J = JOGAR NOVAMENTE", 418,
                0.77, cv::Scalar(100, 230, 255));
    textoCentro(frame, "M = MENU   |   Q = SAIR", 465,
                0.73, cv::Scalar(230, 230, 230));
}

void Jogo::desenharErroCamera(cv::Mat& frame) const {
    frame.setTo(cv::Scalar(33, 33, 41));
    textoCentro(frame, "WEBCAM INDISPONIVEL", 175,
                1.05, cv::Scalar(120, 140, 255));
    textoCentro(frame, "Libere o acesso a camera e feche outros aplicativos", 252,
                0.61, cv::Scalar(240, 240, 240));
    textoCentro(frame, "R = TENTAR NOVAMENTE", 363,
                0.84, cv::Scalar(120, 235, 160));
    textoCentro(frame, "Q = SAIR", 425,
                0.72, cv::Scalar(225, 225, 225));
}

void Jogo::teclaPressionada(int tecla, bool& sair) {
    if (tecla == 'q' || tecla == 'Q' || tecla == 27) {
        sair = true;
    } else if (tecla == 'm' || tecla == 'M') {
        estado_ = Estado::Menu;
        comida_.esconder();
    } else if (tecla == 13 || tecla == 10 || tecla == 'j' || tecla == 'J' || tecla == 32) {
        if (estado_ != Estado::Partida) iniciar();
    }
}

int Jogo::executar() {
    const auto modelo = assets_ / "modelos" / "face_detection_yunet_2026may.onnx";
    if (!detector_.carregar(modelo.string())) {
        std::cerr << "ERRO: nao foi possivel carregar YuNet (OpenCV 5): " << modelo << '\n';
        return 1;
    }
    if (!comida_.carregar(assets_ / "comidas")) {
        std::cerr << "ERRO: verifique os quatro PNGs na pasta assets/comidas.\n";
        return 1;
    }
    if (!std::filesystem::exists(somAcerto_) || !std::filesystem::exists(somFim_)) {
        std::cerr << "ERRO: arquivos WAV ausentes em assets/sons.\n";
        return 1;
    }

    cv::namedWindow(TITULO, cv::WINDOW_AUTOSIZE);
    bool cameraOK = abrirCamera();
    bool sair = false;
    while (!sair) { 
        cv::Mat frame(ALTURA, LARGURA, CV_8UC3, cv::Scalar(35, 35, 40));
        std::optional<cv::Rect> face;

        if (cameraOK) {
            cv::Mat captura;
            if (!camera_.read(captura) || captura.empty()) {
                cameraOK = false;
                camera_.release();
                estado_ = Estado::Menu;
            } else {
                
                cv::flip(captura, captura, 1);
                
                const double zoom = std::max((double)LARGURA / captura.cols,
                                             (double)ALTURA / captura.rows);
                cv::Mat ajustada;
                int novaLargura = std::max(LARGURA, cvRound(captura.cols * zoom));
                int novaAltura = std::max(ALTURA, cvRound(captura.rows * zoom));
                cv::resize(captura, ajustada, cv::Size(novaLargura, novaAltura));
                frame = ajustada(cv::Rect((ajustada.cols - LARGURA) / 2,
                                          (ajustada.rows - ALTURA) / 2,
                                          LARGURA, ALTURA)).clone();
                if (estado_ == Estado::Partida) {
                    // Face atualizada em TODOS os quadros da partida.
                    face = detector_.detectar(frame);
                    atualizar(face);
                }
                switch (estado_) {
                    case Estado::Menu:      desenharMenu(frame); break;
                    case Estado::Partida:   desenharPartida(frame, face); break;
                    case Estado::Resultado: desenharResultado(frame); break;
                }
            }
        }
        if (!cameraOK) desenharErroCamera(frame);

        cv::imshow(TITULO, frame);
        int tecla = cv::waitKey(10);
        if (cameraOK) teclaPressionada(tecla, sair);
        else {
            if (tecla == 'r' || tecla == 'R') cameraOK = abrirCamera();
            if (tecla == 'q' || tecla == 'Q' || tecla == 27) sair = true;
        }
        try {
            if (cv::getWindowProperty(TITULO, cv::WND_PROP_VISIBLE) < 1) sair = true;
        } catch (const cv::Exception&) { sair = true; }
    }
    camera_.release();
    cv::destroyAllWindows();
    return 0;
}
