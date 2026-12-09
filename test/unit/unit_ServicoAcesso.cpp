/** @file unit_ServicoAcesso.cpp
 * @brief Testes unitarios da classe ServicoAcesso.
 */
#include <assert.h>
#include "unit_ServicoAcesso.h"
#include "apoio_handle_body.h"
#include "../../src/servicos/services.h"
#include "../../src/nucleo/system.h"  // teste de caixa-branca: usa a classe concreta

void unit_ServicoAcesso_constructor(void) {
    SistemaSaveFood sistema;
    Sessao g = sistema.entrar("gerente@savefood.demo", "gerente123");
    ServicoAcesso semSistema;
    assert(!semSistema.permitir(g, Papel::Gerente));
    ServicoAcesso acesso(sistema);
    assert(acesso.permitir(g, Papel::Gerente));
}

void unit_ServicoAcesso_copyConstructor(void) {
    SistemaSaveFood sistema;
    Sessao g = sistema.entrar("gerente@savefood.demo", "gerente123");
    ServicoAcesso original(sistema);
    ServicoAcesso copia(original);
    assert(copia.permitir(g, Papel::Gerente, 1));
    // Handle/Body: copia e atribuicao compartilham o body (roteiro do professor).
    SistemaSaveFood sis;
    Sessao gs = sis.entrar("gerente@savefood.demo", "gerente123");
    verificarCopiaCompartilhaBody<ServicoAcesso>([&] { return ServicoAcesso(sis); },
        [&](ServicoAcesso& a, ServicoAcesso& b) { return a.permitir(gs, Papel::Gerente) && b.permitir(gs, Papel::Gerente); });
}

void unit_ServicoAcesso_assignmentOperator(void) {
    SistemaSaveFood sistema;
    Sessao c = sistema.entrar("consumidor@savefood.demo", "consumidor123");
    ServicoAcesso atribuido;
    atribuido = ServicoAcesso(sistema);
    assert(atribuido.permitir(c, Papel::Consumidor));
    // Handle/Body: copia e atribuicao compartilham o body (roteiro do professor).
    SistemaSaveFood sis;
    Sessao gs = sis.entrar("gerente@savefood.demo", "gerente123");
    verificarAtribuicaoCompartilhaBody<ServicoAcesso>([] { return ServicoAcesso(); },
        [&] { return ServicoAcesso(sis); },
        [&](ServicoAcesso& a, ServicoAcesso& b) { return a.permitir(gs, Papel::Gerente) && b.permitir(gs, Papel::Gerente); });
}

void unit_ServicoAcesso_destructor(void) {
    SistemaSaveFood sistema;
    Sessao c = sistema.entrar("consumidor@savefood.demo", "consumidor123");
    ServicoAcesso* acesso = new ServicoAcesso(sistema);
    delete acesso;
    assert(sistema.permitir(c, Perfil::Consumidor));
    // Handle/Body: copia e atribuicao compartilham o body (roteiro do professor).
    SistemaSaveFood sis;
    Sessao gs = sis.entrar("gerente@savefood.demo", "gerente123");
    verificarDestrutorLiberaBody<ServicoAcesso>([&] { return ServicoAcesso(sis); });
}

void unit_ServicoAcesso_permitir(void) {
    SistemaSaveFood sistema;
    Sessao g = sistema.entrar("gerente@savefood.demo", "gerente123");
    Sessao c = sistema.entrar("consumidor@savefood.demo", "consumidor123");
    ServicoAcesso acesso(sistema);
    assert(acesso.permitir(g, Papel::Gerente, 1));
    assert(!acesso.permitir(g, Papel::Gerente, 2));  // restaurante de outro gerente
    assert(!acesso.permitir(c, Papel::Gerente));
    assert(acesso.permitir(c, Papel::Consumidor));
    sistema.sair(c);
    assert(!acesso.permitir(c, Papel::Consumidor));  // sessao encerrada
}

void run_unit_test_ServicoAcesso(void) {
    unit_ServicoAcesso_constructor();
    unit_ServicoAcesso_copyConstructor();
    unit_ServicoAcesso_assignmentOperator();
    unit_ServicoAcesso_destructor();
    unit_ServicoAcesso_permitir();
}
