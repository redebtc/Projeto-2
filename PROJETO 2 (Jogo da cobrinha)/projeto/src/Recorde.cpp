#include "Recorde.h"
#include <fstream>
#include <iostream>
#include <algorithm>

Recorde::Recorde(const std::filesystem::path& arquivo) : arquivo_(arquivo) {
    std::ifstream leitura(arquivo_);
    int valorLido = 0;
    if (leitura >> valorLido) melhor_ = std::max(0, valorLido);
}

bool Recorde::atualizar(int pontos) {
    if (pontos <= melhor_) return false;
    std::ofstream escrita(arquivo_, std::ios::trunc);
    if (!escrita || !(escrita << pontos << '\n')) {
        std::cerr << "ERRO ao salvar recorde em " << arquivo_ << '\n';
        return false;
    }
    melhor_ = pontos;
    return true;
}
