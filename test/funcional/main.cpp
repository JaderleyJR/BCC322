/** @file
 * @brief Ponto de entrada dos testes funcionais.
 */
#include "funcional_tests.h"

#include <iostream>

/** @brief Executa os quatro testes e retorna 1 se algum falhar, ou 0 em sucesso. */
int main() {
    std::cout << "=== SaveFood - testes funcionais ===\n";
    const bool teste1 = testeReservarQuantidade();
    const bool teste2 = testeCancelarReserva();
    const bool teste3 = testeConfirmarRetirada();
    const bool teste4 = testeRedeDeSistemas();

    if (teste1 && teste2 && teste3 && teste4) {
        std::cout << "Todos os 4 testes funcionais passaram.\n";
        return 0;
    }
    return 1;
}
