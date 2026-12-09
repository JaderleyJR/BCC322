/** @file unit_Body.cpp
 * @brief Testes unitarios da classe Body do template Handle/Body.
 */
#include <assert.h>
#include <type_traits>
#include "unit_Body.h"
#include "apoio_handle_body.h"
#include "../../src/dominio/handleBody.h"

namespace {
int destrutoresDerivados = 0;

/** @brief Body de teste que registra a propria destruicao. */
class CorpoTeste : public Body {
public:
    ~CorpoTeste() override { ++destrutoresDerivados; }
};
}

void unit_Body_constructor(void) {
    static_assert(!std::is_copy_constructible<Body>::value, "Body nao deve ser copiavel");
    const Contagem antes = Contagem::agora();
    CorpoTeste* corpo = new CorpoTeste;
    assert(corpo->refCount() == 0);
    assert(Contagem::agora().bodiesCriados - antes.bodiesCriados == 1);
    corpo->attach();
    corpo->detach();   // libera o objeto de teste
}

void unit_Body_attach(void) {
    CorpoTeste* corpo = new CorpoTeste;
    corpo->attach();
    corpo->attach();
    assert(corpo->refCount() == 2);
    corpo->detach();
    corpo->detach();
}

void unit_Body_detach(void) {
    CorpoTeste* corpo = new CorpoTeste;
    corpo->attach();
    corpo->attach();
    const Contagem antes = Contagem::agora();
    corpo->detach();
    assert(corpo->refCount() == 1);
    assert(Contagem::agora().bodiesDestruidos == antes.bodiesDestruidos); // ainda referenciado
    corpo->detach();                                                       // zero: delete this
    assert(Contagem::agora().bodiesDestruidos - antes.bodiesDestruidos == 1);
}

void unit_Body_refCount(void) {
    CorpoTeste* corpo = new CorpoTeste;
    assert(corpo->refCount() == 0);
    corpo->attach();
    assert(corpo->refCount() == 1);
    corpo->detach();
}

void unit_Body_destructor(void) {
    const int antes = destrutoresDerivados;
    CorpoTeste* corpo = new CorpoTeste;
    corpo->attach();
    corpo->detach();   // delete this pelo ponteiro para Body
    assert(destrutoresDerivados - antes == 1);
}

void run_unit_test_Body(void) {
    unit_Body_constructor();
    unit_Body_attach();
    unit_Body_detach();
    unit_Body_refCount();
    unit_Body_destructor();
}
