/** @file unit_Sessao.cpp
 * @brief Testes unitarios da classe Sessao.
 *
 * O construtor com parametros e privado (somente o SistemaSaveFood cria
 * sessoes validas), por isso ele e exercitado por meio de entrar().
 */
#include <assert.h>
#include "unit_Sessao.h"
#include "apoio_handle_body.h"
#include "../../src/nucleo/system.h"

void unit_Sessao_constructor(void) {
    Sessao padrao;
    assert(!padrao.ativa());
    assert(!padrao.autenticada());

    SistemaSaveFood sistema;
    Sessao valida = sistema.entrar("consumidor@savefood.demo", "consumidor123");
    assert(valida.ativa());
}

void unit_Sessao_copyConstructor(void) {
    SistemaSaveFood sistema;
    verificarCopiaCompartilhaBody<Sessao>(
        [&] { return sistema.entrar("gerente@savefood.demo", "gerente123"); },
        [&](const Sessao& a, const Sessao& b) {
            return a.ativa() && b.ativa() && sistema.permitir(a, Perfil::Gerente, 1);
        });
    // Encerrar uma copia encerra todas: o estado esta no body compartilhado.
    Sessao original = sistema.entrar("gerente@savefood.demo", "gerente123");
    Sessao copia(original);
    assert(sistema.sair(copia));
    assert(!original.ativa());
}

void unit_Sessao_assignmentOperator(void) {
    SistemaSaveFood sistema;
    verificarAtribuicaoCompartilhaBody<Sessao>(
        [&] { return sistema.entrar("gerente@savefood.demo", "gerente123"); },
        [&] { return sistema.entrar("consumidor@savefood.demo", "consumidor123"); },
        [&](const Sessao& a, const Sessao& b) {
            // s3 passou a ser a sessao do consumidor (a de s4).
            return a.ativa() && sistema.permitir(a, Perfil::Consumidor) &&
                   !sistema.permitir(a, Perfil::Gerente) && b.ativa();
        });
}

void unit_Sessao_destructor(void) {
    SistemaSaveFood sistema;
    verificarDestrutorLiberaBody<Sessao>(
        [&] { return sistema.entrar("consumidor@savefood.demo", "consumidor123"); });
    // Destruir uma copia nao encerra a sessao no sistema.
    Sessao original = sistema.entrar("consumidor@savefood.demo", "consumidor123");
    Sessao* copia = new Sessao(original);
    delete copia;
    assert(original.ativa() && sistema.permitir(original, Perfil::Consumidor));
}

void unit_Sessao_ativa(void) {
    SistemaSaveFood sistema;
    Sessao s = sistema.entrar("consumidor@savefood.demo", "consumidor123");
    assert(s.ativa());
    assert(sistema.sair(s));
    assert(!s.ativa());
    Sessao recusada = sistema.entrar("consumidor@savefood.demo", "senhaErrada");
    assert(!recusada.ativa());
}

void unit_Sessao_autenticada(void) {
    SistemaSaveFood sistema;
    Sessao s = sistema.entrar("gerente@savefood.demo", "gerente123");
    assert(s.autenticada() == s.ativa());
    assert(s.autenticada());
    sistema.sair(s);
    assert(!s.autenticada());
}

void run_unit_test_Sessao(void) {
    unit_Sessao_constructor();
    unit_Sessao_copyConstructor();
    unit_Sessao_assignmentOperator();
    unit_Sessao_destructor();
    unit_Sessao_ativa();
    unit_Sessao_autenticada();
}
