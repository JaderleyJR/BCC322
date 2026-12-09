/** @file unit_Handle.cpp
 * @brief Testes unitarios do template Handle, baseados no main.cpp do professor.
 *
 * Usa um par handle/body de teste equivalente ao SystemHandle/SystemBody
 * do exemplo (nome e valor), com acesso a contagem de referencias.
 */
#include <assert.h>
#include <string>
#include "unit_Handle.h"
#include "apoio_handle_body.h"
#include "../../src/dominio/handleBody.h"

namespace {
/** @brief Body de teste, como o SystemBody do professor. */
class SystemBodyTeste : public Body {
public:
    std::string nome;
    double valor = 0.0;
};

/** @brief Handle de teste, como o SystemHandle do professor. */
class SystemHandleTeste : public Handle<SystemBodyTeste> {
public:
    SystemHandleTeste() = default;
    SystemHandleTeste(const std::string& nome, double valor) {
        pImpl_->nome = nome;
        pImpl_->valor = valor;
    }
    std::string getName() const { return pImpl_->nome; }
    double getValue() const { return pImpl_->valor; }
    void setValue(double v) { pImpl_->valor = v; }
    int referencias() const { return pImpl_->refCount(); }
    const void* body() const { return pImpl_; }
};
}

void unit_Handle_constructor(void) {
    const Contagem antes = Contagem::agora();
    SystemHandleTeste padrao;
    SystemHandleTeste s("tiago", 7);
    const Contagem depois = Contagem::agora();
    assert(depois.handlesCriados - antes.handlesCriados == 2);
    assert(depois.bodiesCriados - antes.bodiesCriados == 2);
    assert(padrao.referencias() == 1 && s.referencias() == 1);
    assert(padrao.body() != s.body());
    assert(s.getName() == "tiago" && s.getValue() == 7);
}

void unit_Handle_copyConstructor(void) {
    SystemHandleTeste s3("tiago", 7);
    const Contagem antes = Contagem::agora();
    SystemHandleTeste copia(s3);
    assert(Contagem::agora().handlesCriados - antes.handlesCriados == 1);
    assert(Contagem::agora().bodiesCriados == antes.bodiesCriados);
    assert(copia.body() == s3.body());
    assert(s3.referencias() == 2);
    copia.setValue(99);
    assert(s3.getValue() == 99);           // alteracao visivel pelos dois handles
}

void unit_Handle_assignmentOperator(void) {
    const Contagem inicio = Contagem::agora();
    {   // "Faca o teste COM e SEM as chaves" (main.cpp do professor)
        SystemHandleTeste s3("tiago", 7), s4("antonio", 8);
        assert(s3.getName() == "tiago" && s4.getName() == "antonio");

        const Contagem antes = Contagem::agora();
        s3 = s4;                            // o body "tiago" perde sua unica referencia
        assert(Contagem::agora().bodiesDestruidos - antes.bodiesDestruidos == 1);
        assert(s3.getName() == "antonio" && s3.body() == s4.body());
        assert(s4.referencias() == 2);

        const Contagem antesAuto = Contagem::agora();
        SystemHandleTeste& mesmo = s3;
        s3 = mesmo;                         // s3 = s3: nada muda
        assert(Contagem::agora() == antesAuto);
        assert(s4.referencias() == 2 && s3.getName() == "antonio");
    }
    // Created handles == Deleted handles e Created bodies == Deleted bodies
    assert(Contagem::agora().handlesVivos() == inicio.handlesVivos());
    assert(Contagem::agora().bodiesVivos() == inicio.bodiesVivos());
}

void unit_Handle_destructor(void) {
    SystemHandleTeste s4("antonio", 8);
    const Contagem antes = Contagem::agora();
    {
        SystemHandleTeste copia(s4);
        assert(s4.referencias() == 2);
    }
    assert(s4.referencias() == 1);                                  // so liberou a referencia
    assert(Contagem::agora().bodiesDestruidos == antes.bodiesDestruidos);
    assert(Contagem::agora().handlesDestruidos - antes.handlesDestruidos == 1);

    SystemHandleTeste* ultimo = new SystemHandleTeste("unico", 1);
    const Contagem antesDelete = Contagem::agora();
    delete ultimo;                                                  // ultimo handle: destroi o body
    assert(Contagem::agora().bodiesDestruidos - antesDelete.bodiesDestruidos == 1);
}

void run_unit_test_Handle(void) {
    unit_Handle_constructor();
    unit_Handle_copyConstructor();
    unit_Handle_assignmentOperator();
    unit_Handle_destructor();
}
