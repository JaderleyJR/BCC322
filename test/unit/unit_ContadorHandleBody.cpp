/** @file unit_ContadorHandleBody.cpp
 * @brief Testes unitarios da classe ContadorHandleBody.
 *
 * Cada registro manual e compensado pelo seu par (criado/destruido) para
 * nao desequilibrar a conferencia final de vazamentos feita em main.cpp.
 */
#include <assert.h>
#include <type_traits>
#include "unit_ContadorHandleBody.h"
#include "../../src/dominio/contadorHandleBody.h"
#include "../../src/dominio/model.h"

void unit_ContadorHandleBody_constructor(void) {
    static_assert(!std::is_default_constructible<ContadorHandleBody>::value,
                  "ContadorHandleBody nao deve ser instanciavel");
}

void unit_ContadorHandleBody_handleCriado(void) {
    const long antes = ContadorHandleBody::numHandleCreated();
    ContadorHandleBody::handleCriado();
    assert(ContadorHandleBody::numHandleCreated() == antes + 1);
    ContadorHandleBody::handleDestruido();
}

void unit_ContadorHandleBody_handleDestruido(void) {
    ContadorHandleBody::handleCriado();
    const long antes = ContadorHandleBody::numHandleDeleted();
    ContadorHandleBody::handleDestruido();
    assert(ContadorHandleBody::numHandleDeleted() == antes + 1);
}

void unit_ContadorHandleBody_bodyCriado(void) {
    const long antes = ContadorHandleBody::numBodyCreated();
    ContadorHandleBody::bodyCriado();
    assert(ContadorHandleBody::numBodyCreated() == antes + 1);
    ContadorHandleBody::bodyDestruido();
}

void unit_ContadorHandleBody_bodyDestruido(void) {
    ContadorHandleBody::bodyCriado();
    const long antes = ContadorHandleBody::numBodyDeleted();
    ContadorHandleBody::bodyDestruido();
    assert(ContadorHandleBody::numBodyDeleted() == antes + 1);
}

void unit_ContadorHandleBody_numHandleCreated(void) {
    const long antes = ContadorHandleBody::numHandleCreated();
    Oferta a;          // 1 handle
    Oferta b(a);       // +1 handle (copia)
    assert(ContadorHandleBody::numHandleCreated() == antes + 2);
}

void unit_ContadorHandleBody_numHandleDeleted(void) {
    const long antes = ContadorHandleBody::numHandleDeleted();
    { Oferta a; Oferta b(a); }
    assert(ContadorHandleBody::numHandleDeleted() == antes + 2);
}

void unit_ContadorHandleBody_numBodyCreated(void) {
    const long antes = ContadorHandleBody::numBodyCreated();
    Oferta a;          // 1 body
    Oferta b(a);       // copia nao cria body
    assert(ContadorHandleBody::numBodyCreated() == antes + 1);
}

void unit_ContadorHandleBody_numBodyDeleted(void) {
    const long antes = ContadorHandleBody::numBodyDeleted();
    { Oferta a; Oferta b(a); }
    assert(ContadorHandleBody::numBodyDeleted() == antes + 1); // um body, liberado uma vez
}

void run_unit_test_ContadorHandleBody(void) {
    unit_ContadorHandleBody_constructor();
    unit_ContadorHandleBody_handleCriado();
    unit_ContadorHandleBody_handleDestruido();
    unit_ContadorHandleBody_bodyCriado();
    unit_ContadorHandleBody_bodyDestruido();
    unit_ContadorHandleBody_numHandleCreated();
    unit_ContadorHandleBody_numHandleDeleted();
    unit_ContadorHandleBody_numBodyCreated();
    unit_ContadorHandleBody_numBodyDeleted();
}
