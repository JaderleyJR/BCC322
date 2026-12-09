/** @file unit_ContadorHandleBody.h
 * @brief Assinaturas dos testes unitarios da classe ContadorHandleBody.
 */
#ifndef UNIT_CONTADORHANDLEBODY
#define UNIT_CONTADORHANDLEBODY

/** @brief Verifica que a classe nao pode ser instanciada. */
void unit_ContadorHandleBody_constructor(void);
/** @brief Testa ContadorHandleBody::handleCriado(). */
void unit_ContadorHandleBody_handleCriado(void);
/** @brief Testa ContadorHandleBody::handleDestruido(). */
void unit_ContadorHandleBody_handleDestruido(void);
/** @brief Testa ContadorHandleBody::bodyCriado(). */
void unit_ContadorHandleBody_bodyCriado(void);
/** @brief Testa ContadorHandleBody::bodyDestruido(). */
void unit_ContadorHandleBody_bodyDestruido(void);
/** @brief Testa ContadorHandleBody::numHandleCreated(). */
void unit_ContadorHandleBody_numHandleCreated(void);
/** @brief Testa ContadorHandleBody::numHandleDeleted(). */
void unit_ContadorHandleBody_numHandleDeleted(void);
/** @brief Testa ContadorHandleBody::numBodyCreated(). */
void unit_ContadorHandleBody_numBodyCreated(void);
/** @brief Testa ContadorHandleBody::numBodyDeleted(). */
void unit_ContadorHandleBody_numBodyDeleted(void);
/** @brief Executa todos os testes unitarios de ContadorHandleBody. */
void run_unit_test_ContadorHandleBody(void);

#endif
