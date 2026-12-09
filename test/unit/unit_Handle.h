/** @file unit_Handle.h
 * @brief Assinaturas dos testes unitarios do template Handle (handleBody.h).
 */
#ifndef UNIT_HANDLE
#define UNIT_HANDLE

/** @brief Testa Handle(): cria um body novo com uma referencia. */
void unit_Handle_constructor(void);
/** @brief Testa Handle(const Handle&): compartilha o body e soma uma referencia. */
void unit_Handle_copyConstructor(void);
/** @brief Testa Handle::operator=: roteiro s3 = s4 / s3 = s3 do professor. */
void unit_Handle_assignmentOperator(void);
/** @brief Testa ~Handle(): libera uma referencia; o ultimo handle destroi o body. */
void unit_Handle_destructor(void);
/** @brief Executa todos os testes unitarios de Handle. */
void run_unit_test_Handle(void);

#endif
