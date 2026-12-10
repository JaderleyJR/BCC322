/** @file fabrica_sistema.cpp
 * @brief Implementacao da FabricaSistema e do destrutor da interface do nucleo.
 */
#include "system.h"
#include "sistema_composto.h"

// Definido aqui (e nao inline) para que a tabela virtual e as informacoes de
// tipo de ISistemaSaveFood fiquem dentro do componente savefood_nucleo.
ISistemaSaveFood::~ISistemaSaveFood() = default;

ISistemaComposto::~ISistemaComposto() = default;

std::unique_ptr<ISistemaSaveFood> FabricaSistema::criarSistema() {
    return std::make_unique<SistemaSaveFood>();
}

std::unique_ptr<ISistemaSaveFood> FabricaSistema::criarSistema(const std::string& nome,
                                                               const std::string& prefixoGerentes) {
    return std::make_unique<SistemaSaveFood>(nome, prefixoGerentes);
}

std::unique_ptr<ISistemaComposto> FabricaSistema::criarSistemaComposto(const std::string& nome) {
    return std::make_unique<SistemaComposto>(nome);
}
