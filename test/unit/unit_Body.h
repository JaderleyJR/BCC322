/** @file unit_Body.h
 * @brief Assinaturas dos testes unitarios da classe Body (handleBody.h).
 */
#ifndef UNIT_BODY
#define UNIT_BODY

/** @brief Testa Body(): comeca sem referencias e nao pode ser copiado. */
void unit_Body_constructor(void);
/** @brief Testa Body::attach(). */
void unit_Body_attach(void);
/** @brief Testa Body::detach(): destroi o body ao chegar a zero referencias. */
void unit_Body_detach(void);
/** @brief Testa Body::refCount(). */
void unit_Body_refCount(void);
/** @brief Testa ~Body(): destrutor virtual chama o destrutor da classe derivada. */
void unit_Body_destructor(void);
/** @brief Executa todos os testes unitarios de Body. */
void run_unit_test_Body(void);

#endif
