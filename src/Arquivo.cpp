#include "Arquivo.hpp"
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
void separarCampos(const std::string& linha, std::vector<std::string>& campos) {
    campos.clear();
    std::size_t inicio = 0;
    while (true) {
        const std::size_t separador = linha.find(';', inicio);
        if (separador == std::string::npos) {
            campos.push_back(linha.substr(inicio));
            return;
        }
        campos.push_back(linha.substr(inicio, separador - inicio));
        inicio = separador + 1;
    }
}

std::string contexto(std::size_t numeroLinha, const std::string& mensagem) {
    return "Dados invalidos na linha " + std::to_string(numeroLinha) + ": " + mensagem;
}

void exigir(bool condicao, std::size_t numeroLinha, const std::string& mensagem) {
    if (!condicao) throw std::runtime_error(contexto(numeroLinha, mensagem));
}

void exigirCampos(const std::vector<std::string>& campos, std::size_t quantidade,
                  std::size_t numeroLinha) {
    exigir(campos.size() == quantidade, numeroLinha, "quantidade de campos incorreta.");
}

int lerInteiro(const std::string& texto, std::size_t numeroLinha) {
    exigir(!texto.empty(), numeroLinha, "campo numerico vazio.");
    int valor = 0;
    for (char caractere : texto) {
        exigir(caractere >= '0' && caractere <= '9', numeroLinha,
               "campo numerico invalido.");
        const int digito = caractere - '0';
        exigir(valor <= (std::numeric_limits<int>::max() - digito) / 10,
               numeroLinha, "campo numerico fora do limite.");
        valor = valor * 10 + digito;
    }
    return valor;
}

void validarItem(int codigo, const std::string& nome, int peso,
                 std::size_t numeroLinha) {
    exigir(codigo > 0, numeroLinha, "codigo invalido.");
    exigir(!nome.empty() && nome.size() <= 60, numeroLinha, "nome invalido.");
    exigir(peso >= 1 && peso <= Inventario::CAPACIDADE,
           numeroLinha, "peso invalido.");
}
}

void Arquivo::salvar(const Inventario& inventario, const std::string& caminho) const {
    if (caminho.empty()) throw std::invalid_argument("Nome do arquivo vazio.");
    std::ofstream saida(caminho.c_str(), std::ios::out | std::ios::trunc);
    if (!saida.is_open())
        throw std::runtime_error("Nao foi possivel abrir o arquivo para salvar: " + caminho);

    for (const auto& par : inventario.pocoes()) {
        const Pocao& pocao = par.second;
        saida << "P;" << pocao.codigo() << ';' << pocao.nome() << ';'
              << pocao.peso() << ';' << pocao.quantidade() << ';' << pocao.cura() << '\n';
    }
    for (const auto& par : inventario.equipamentos()) {
        const Equipamento& equipamento = par.second;
        saida << "E;" << equipamento.codigo() << ';' << equipamento.nome() << ';'
              << equipamento.peso() << ';' << equipamento.quantidade() << ';'
              << equipamento.bonus() << '\n';
    }
    for (const std::string& evento : inventario.historico())
        saida << "H;" << evento << '\n';
    saida << "C;" << inventario.personagem().vida() << ';'
          << inventario.personagem().equipamento() << '\n';
    saida.flush();
    if (!saida)
        throw std::runtime_error("Falha ao gravar o arquivo: " + caminho);
    saida.close();
    if (!saida)
        throw std::runtime_error("Falha ao concluir o arquivo: " + caminho);
}

void Arquivo::carregar(Inventario& inventario, const std::string& caminho) const {
    if (caminho.empty()) throw std::invalid_argument("Nome do arquivo vazio.");

    std::ifstream entrada(caminho.c_str());
    if (!entrada.is_open()) {
        errno = 0;
        std::FILE* teste = std::fopen(caminho.c_str(), "r");
        const int erro = errno;
        if (teste == nullptr && erro == ENOENT) return;
        if (teste != nullptr) std::fclose(teste);
        throw std::runtime_error("Nao foi possivel abrir o arquivo: " + caminho);
    }

    Inventario carregado;
    std::string linha;
    std::vector<std::string> campos;
    std::vector<std::string> historico;
    std::size_t numeroLinha = 0;
    bool encontrouPersonagem = false;
    int vida = 50;
    int equipamentoAtivo = 0;

    while (std::getline(entrada, linha)) {
        ++numeroLinha;
        if (!linha.empty() && linha[linha.size() - 1] == '\r') linha.erase(linha.size() - 1);
        if (linha.empty()) continue;
        separarCampos(linha, campos);
        if (campos[0] == "P") {
            exigirCampos(campos, 6, numeroLinha);
            const int codigo = lerInteiro(campos[1], numeroLinha);
            const int peso = lerInteiro(campos[3], numeroLinha);
            const int quantidade = lerInteiro(campos[4], numeroLinha);
            const int cura = lerInteiro(campos[5], numeroLinha);
            validarItem(codigo, campos[2], peso, numeroLinha);
            exigir(quantidade >= 1 && quantidade <= Inventario::MAX_QUANTIDADE,
                   numeroLinha, "quantidade fora do limite.");
            exigir(cura >= 1 && cura <= 100, numeroLinha, "cura fora do limite.");
            const Resultado<int> cadastro = carregado.cadastrar(
                Pocao(codigo, campos[2], peso, cura));
            exigir(cadastro.sucesso, numeroLinha, cadastro.mensagem);
            if (quantidade > 1) {
                exigir(quantidade - 1 <=
                       (Inventario::CAPACIDADE - carregado.pesoTotal()) / peso,
                       numeroLinha, "capacidade excedida.");
                carregado.coletar(codigo, quantidade - 1);
            }
        } else if (campos[0] == "E") {
            exigirCampos(campos, 6, numeroLinha);
            const int codigo = lerInteiro(campos[1], numeroLinha);
            const int peso = lerInteiro(campos[3], numeroLinha);
            const int quantidade = lerInteiro(campos[4], numeroLinha);
            const int bonus = lerInteiro(campos[5], numeroLinha);
            validarItem(codigo, campos[2], peso, numeroLinha);
            exigir(quantidade >= 1 && quantidade <= Inventario::MAX_QUANTIDADE,
                   numeroLinha, "quantidade fora do limite.");
            exigir(bonus >= 1 && bonus <= 100, numeroLinha, "bonus fora do limite.");
            const Resultado<int> cadastro = carregado.cadastrar(
                Equipamento(codigo, campos[2], peso, bonus));
            exigir(cadastro.sucesso, numeroLinha, cadastro.mensagem);
            if (quantidade > 1) {
                exigir(quantidade - 1 <=
                       (Inventario::CAPACIDADE - carregado.pesoTotal()) / peso,
                       numeroLinha, "capacidade excedida.");
                carregado.coletar(codigo, quantidade - 1);
            }
        } else if (campos[0] == "H") {
            exigirCampos(campos, 2, numeroLinha);
            exigir(!campos[1].empty(), numeroLinha, "evento vazio.");
            historico.push_back(campos[1]);
        } else if (campos[0] == "C") {
            exigirCampos(campos, 3, numeroLinha);
            exigir(!encontrouPersonagem, numeroLinha, "registro do personagem repetido.");
            vida = lerInteiro(campos[1], numeroLinha);
            equipamentoAtivo = lerInteiro(campos[2], numeroLinha);
            encontrouPersonagem = true;
        } else {
            throw std::runtime_error(contexto(numeroLinha, "tipo de registro desconhecido."));
        }
    }
    if (entrada.bad()) throw std::runtime_error("Falha ao ler o arquivo: " + caminho);
    carregado.limparHistorico();
    for (const std::string& evento : historico) carregado.restaurarHistorico(evento);
    if (encontrouPersonagem) {
        exigir(vida <= Personagem::VIDA_MAXIMA, numeroLinha, "vida fora do limite.");
        exigir(equipamentoAtivo == 0 ||
               carregado.equipamentos().find(equipamentoAtivo) != carregado.equipamentos().end(),
               numeroLinha, "equipamento ativo nao encontrado.");
        carregado.restaurarEstado(vida, equipamentoAtivo);
    }
    inventario = carregado;
}


