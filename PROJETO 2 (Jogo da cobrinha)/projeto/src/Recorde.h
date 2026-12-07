#pragma once
#include <filesystem>


class Recorde {
public:
    explicit Recorde(const std::filesystem::path& arquivo);
    int valor() const { return melhor_; }
    bool atualizar(int pontos);
private:
    std::filesystem::path arquivo_;
    int melhor_ = 0;
};
