/** @file
 * @brief Ponto de entrada do SaveFood (camada de apresentacao).
 *
 * O programa principal nao conhece nenhuma classe concreta (so le os
 * contadores de depuracao do Handle/Body): o sistema e
 * criado pela FabricaSistema e os servicos pela FabricaServicos, cada um
 * implementado em sua propria biblioteca compartilhada.
 */
#include "apresentacao/flow.h"
#include "dominio/contadorHandleBody.h"

#include <exception>
#include <iostream>
#include <memory>

/** @brief Executa a demonstracao e trata falhas inesperadas.
 * @return 0 em sucesso, 1 em erro.
 */
int main() {
    try {
        std::cout << "=== SaveFood - demonstracao (camadas + Handle/Body + Composite) ===\n";
        {
            std::unique_ptr<ISistemaSaveFood> sistema = FabricaSistema::criarSistema();
            executarDemonstracao(*sistema, std::cout);
        }
        std::cout << "\n=== Composite: sistemas feitos de sistemas ===\n";
        executarDemonstracaoRede(std::cout);   // o sistema e destruido aqui: todos os bodies devem ser liberados
        // Relatorio do idioma Handle/Body, como no main.cpp do professor.
        std::cout << "Created handles: " << ContadorHandleBody::numHandleCreated() << '\n'
                  << "Deleted handles: " << ContadorHandleBody::numHandleDeleted() << '\n'
                  << "Created bodies: " << ContadorHandleBody::numBodyCreated() << '\n'
                  << "Deleted bodies: " << ContadorHandleBody::numBodyDeleted() << '\n';
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "Erro: " << erro.what() << '\n';
    } catch (...) {
        std::cerr << "Erro inesperado na demonstracao.\n";
    }
    return 1;
}
