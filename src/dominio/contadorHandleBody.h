/** @file contadorHandleBody.h
 * @brief Contadores de depuracao do template Handle/Body.
 *
 * Equivalem as variaveis numHandleCreated, numHandleDeleted, numBodyCreated
 * e numBodyDeleted do exemplo do professor (SistemaImpl.h / main.cpp).
 * Ficam dentro do componente de dominio para que todas as bibliotecas e
 * executaveis compartilhem os mesmos contadores. Sao atomicos porque o
 * SaveFood atende requisicoes concorrentes.
 */
#ifndef SAVEFOOD_CONTADOR_HANDLE_BODY_H
#define SAVEFOOD_CONTADOR_HANDLE_BODY_H

#include "../exportacao.h"

/** @brief Contadores globais de handles e bodies criados e destruidos. */
class SAVEFOOD_DOMINIO_API ContadorHandleBody {
public:
    /** @brief So possui metodos estaticos; nao deve ser instanciada. */
    ContadorHandleBody() = delete;

    /** @brief Registra a criacao de um handle (construtor ou copia). */
    static void handleCriado();
    /** @brief Registra a destruicao de um handle. */
    static void handleDestruido();
    /** @brief Registra a criacao de um body. */
    static void bodyCriado();
    /** @brief Registra a destruicao de um body (ultima referencia liberada). */
    static void bodyDestruido();

    /** @brief Total de handles criados (numHandleCreated). */
    static long numHandleCreated();
    /** @brief Total de handles destruidos (numHandleDeleted). */
    static long numHandleDeleted();
    /** @brief Total de bodies criados (numBodyCreated). */
    static long numBodyCreated();
    /** @brief Total de bodies destruidos (numBodyDeleted). */
    static long numBodyDeleted();
};

#endif
