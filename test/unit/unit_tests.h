/** @file unit_tests.h
 * @brief Assinaturas dos testes unitarios das funcoes de escopo global.
 */
#ifndef UNIT_TESTS
#define UNIT_TESTS

/** @brief Testa a funcao global executarDemonstracao() (src/flow.h). */
void unit_executarDemonstracao(void);
/** @brief Testa a funcao global descreverArvore() (src/apresentacao/flow.h). */
void unit_descreverArvore(void);
/** @brief Testa a funcao global executarDemonstracaoRede() (src/apresentacao/flow.h). */
void unit_executarDemonstracaoRede(void);
/** @brief Executa todos os testes unitarios das funcoes globais. */
void run_unit_test_globals(void);

#endif
