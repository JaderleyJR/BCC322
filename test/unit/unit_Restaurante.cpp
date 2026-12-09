/** @file unit_Restaurante.cpp
 * @brief Testes unitarios da classe Restaurante.
 */
#include <assert.h>
#include "unit_Restaurante.h"
#include "apoio_handle_body.h"
#include "../../src/dominio/model.h"

void unit_Restaurante_constructor(void) {
    Restaurante padrao;
    assert(padrao.id() == 0);
    assert(padrao.nome().empty());

    Restaurante r(1, "Restaurante A");
    assert(r.id() == 1);
    assert(r.nome() == "Restaurante A");
}

void unit_Restaurante_copyConstructor(void) {
    // A copia nao duplica os dados: compartilha o mesmo body.
    verificarCopiaCompartilhaBody<Restaurante>(
        [] { return Restaurante(2, "Restaurante B"); },
        [](const Restaurante& a, const Restaurante& b) { return a.id() == b.id() && &a.nome() == &b.nome(); });
}

void unit_Restaurante_assignmentOperator(void) {
    // Roteiro s3 = s4 / s3 = s3 do professor.
    verificarAtribuicaoCompartilhaBody<Restaurante>(
        [] { return Restaurante(3, "tiago"); },
        [] { return Restaurante(4, "antonio"); },
        [](const Restaurante& a, const Restaurante& b) { return a.nome() == "antonio" && &a.nome() == &b.nome(); });
}

void unit_Restaurante_destructor(void) {
    verificarDestrutorLiberaBody<Restaurante>([] { return Restaurante(4, "Restaurante D"); });
}

void unit_Restaurante_id(void) {
    Restaurante r(10, "Qualquer");
    assert(r.id() == 10);
}

void unit_Restaurante_nome(void) {
    Restaurante r(1, "Cantina da UFOP");
    assert(r.nome() == "Cantina da UFOP");
}

void run_unit_test_Restaurante(void) {
    unit_Restaurante_constructor();
    unit_Restaurante_copyConstructor();
    unit_Restaurante_assignmentOperator();
    unit_Restaurante_destructor();
    unit_Restaurante_id();
    unit_Restaurante_nome();
}
