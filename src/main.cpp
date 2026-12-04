#include "Interface.hpp" 
#include <iostream>
#include <string>
int main(int argc, char* argv[]) {
    const std::string caminhoDados = argc > 1 ? argv[1] : "dados_mochila.txt";
    Interface interface(std::cin, std::cout, caminhoDados);
    interface.executar();
    return 0;
}

