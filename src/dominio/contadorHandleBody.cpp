/** @file contadorHandleBody.cpp
 * @brief Implementacao dos contadores de depuracao do template Handle/Body.
 */
#include "contadorHandleBody.h"

#include <atomic>

namespace {
std::atomic<long> handlesCriados(0);
std::atomic<long> handlesDestruidos(0);
std::atomic<long> bodiesCriados(0);
std::atomic<long> bodiesDestruidos(0);
}

void ContadorHandleBody::handleCriado() { ++handlesCriados; }
void ContadorHandleBody::handleDestruido() { ++handlesDestruidos; }
void ContadorHandleBody::bodyCriado() { ++bodiesCriados; }
void ContadorHandleBody::bodyDestruido() { ++bodiesDestruidos; }

long ContadorHandleBody::numHandleCreated() { return handlesCriados.load(); }
long ContadorHandleBody::numHandleDeleted() { return handlesDestruidos.load(); }
long ContadorHandleBody::numBodyCreated() { return bodiesCriados.load(); }
long ContadorHandleBody::numBodyDeleted() { return bodiesDestruidos.load(); }
