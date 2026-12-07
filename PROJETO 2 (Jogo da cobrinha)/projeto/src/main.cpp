#include "Jogo.h"
#include <opencv2/core.hpp>
#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        Jogo jogo(argc > 0 && argv[0] ? argv[0] : "JogoSerpenteFacial");
        return jogo.executar();
    } catch (const cv::Exception& erro) {
        std::cerr << "Erro OpenCV: " << erro.what() << '\n';
    } catch (const std::exception& erro) {
        std::cerr << "Erro: " << erro.what() << '\n';
    }
    return 1;
}
