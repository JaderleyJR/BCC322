/** @file apoio_handle_body.h
 * @brief Verificacoes reutilizaveis do uso do template Handle/Body.
 *
 * Reproduzem, para qualquer classe handle do SaveFood, o roteiro do
 * main.cpp do professor: criar dois handles, copiar, atribuir (s3 = s4),
 * autoatribuir (s3 = s3) e sair do escopo, conferindo os contadores
 * numHandleCreated, numHandleDeleted, numBodyCreated e numBodyDeleted.
 *
 * Como alguns bodies contem outros handles (o body do sistema guarda
 * ofertas, o body de um servico guarda uma sessao), as verificacoes medem
 * antes quantos bodies vivos o objeto acrescenta e comparam com esse valor.
 */
#ifndef APOIO_HANDLE_BODY_H
#define APOIO_HANDLE_BODY_H

#include <assert.h>
#include "../../src/dominio/contadorHandleBody.h"

/** @brief Fotografia dos quatro contadores do template. */
struct Contagem {
    long handlesCriados;
    long handlesDestruidos;
    long bodiesCriados;
    long bodiesDestruidos;

    /** @brief Le os contadores neste instante. */
    static Contagem agora() {
        return Contagem{ContadorHandleBody::numHandleCreated(), ContadorHandleBody::numHandleDeleted(),
                        ContadorHandleBody::numBodyCreated(), ContadorHandleBody::numBodyDeleted()};
    }
    /** @brief Handles existentes (criados - destruidos). */
    long handlesVivos() const { return handlesCriados - handlesDestruidos; }
    /** @brief Bodies existentes (criados - destruidos). */
    long bodiesVivos() const { return bodiesCriados - bodiesDestruidos; }
    /** @brief Igualdade dos quatro contadores. */
    bool operator==(const Contagem& o) const {
        return handlesCriados == o.handlesCriados && handlesDestruidos == o.handlesDestruidos &&
               bodiesCriados == o.bodiesCriados && bodiesDestruidos == o.bodiesDestruidos;
    }
};

/** @brief Construtor de copia: cria exatamente 1 handle, nenhum body, e compartilha o body.
 * @param criar Funcao que devolve um handle novo.
 * @param compartilham Predicado que comprova que dois handles usam o mesmo body.
 */
template <class H, class Criar, class Compartilham>
void verificarCopiaCompartilhaBody(Criar criar, Compartilham compartilham) {
    const Contagem inicio = Contagem::agora();
    {
        H original = criar();
        const Contagem antes = Contagem::agora();
        H copia(original);
        const Contagem depois = Contagem::agora();
        assert(depois.handlesCriados - antes.handlesCriados == 1); // so o novo handle
        assert(depois.bodiesCriados == antes.bodiesCriados);       // nenhum body novo
        assert(compartilham(copia, original));
    }
    // Sair do escopo libera tudo: nada vaza.
    assert(Contagem::agora().bodiesVivos() == inicio.bodiesVivos());
    assert(Contagem::agora().handlesVivos() == inicio.handlesVivos());
}

/** @brief Roteiro s3 = s4 / s3 = s3 do main.cpp do professor.
 *
 * Depois de s3 = s4, o body antigo de s3 (com tudo o que ele continha) e
 * destruido e s3 passa a compartilhar o body de s4; a autoatribuicao nao
 * altera nenhum contador.
 */
template <class H, class CriarA, class CriarB, class Compartilham>
void verificarAtribuicaoCompartilhaBody(CriarA criarA, CriarB criarB, Compartilham compartilham) {
    const Contagem inicio = Contagem::agora();
    {
        // Bodies que pertencem so a s3 (bodies compartilhados com objetos de
        // fora, como a sessao guardada por um servico, nao entram na conta).
        const Contagem antesS3 = Contagem::agora();
        H s3 = criarA();
        const long bodiesDeS3 = Contagem::agora().bodiesVivos() - antesS3.bodiesVivos();
        assert(bodiesDeS3 >= 1);
        H s4 = criarB();

        const Contagem antes = Contagem::agora();
        s3 = s4;
        const Contagem depois = Contagem::agora();
        assert(depois.bodiesDestruidos - antes.bodiesDestruidos == bodiesDeS3); // body de s3 liberado
        assert(depois.bodiesCriados == antes.bodiesCriados);                   // nada e copiado
        assert(depois.handlesCriados == antes.handlesCriados);
        assert(compartilham(s3, s4));

        const Contagem antesAuto = Contagem::agora();
        H& mesmo = s3;
        s3 = mesmo;                                                            // s3 = s3
        assert(Contagem::agora() == antesAuto);
        assert(compartilham(s3, s4));
    }
    assert(Contagem::agora().bodiesVivos() == inicio.bodiesVivos());
    assert(Contagem::agora().handlesVivos() == inicio.handlesVivos());
}

/** @brief Destrutor: o body sobrevive enquanto houver handle e e liberado com o ultimo. */
template <class H, class Criar>
void verificarDestrutorLiberaBody(Criar criar) {
    const Contagem inicio = Contagem::agora();
    H* primeiro = new H(criar());
    const long bodiesDoObjeto = Contagem::agora().bodiesVivos() - inicio.bodiesVivos();
    assert(bodiesDoObjeto >= 1);
    H* segundo = new H(*primeiro);

    const Contagem antes = Contagem::agora();
    delete primeiro;                                       // ainda ha uma referencia
    assert(Contagem::agora().bodiesDestruidos == antes.bodiesDestruidos);
    assert(Contagem::agora().handlesDestruidos - antes.handlesDestruidos == 1);

    delete segundo;                                        // ultima referencia
    assert(Contagem::agora().bodiesVivos() == inicio.bodiesVivos());
    assert(Contagem::agora().handlesVivos() == inicio.handlesVivos());
}

#endif
