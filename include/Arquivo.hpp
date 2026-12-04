#ifndef ARQUIVO_HPP
#define ARQUIVO_HPP
#include <string>
#include "Inventario.hpp"

class Arquivo {
public:
    void salvar(const Inventario& inventario, const std::string& caminho) const;
    void carregar(Inventario& inventario, const std::string& caminho) const;
};
#endif

