/** @file unit_SistemaComposto.h
 * @brief Assinaturas dos testes unitarios da classe SistemaComposto (padrao Composite).
 */
#ifndef UNIT_SISTEMACOMPOSTO
#define UNIT_SISTEMACOMPOSTO

/** @brief Testa os construtores (composto vazio, com e sem nome). */
void unit_SistemaComposto_constructor(void);
/** @brief Testa o construtor de copia: compartilha o body (Handle/Body). */
void unit_SistemaComposto_copyConstructor(void);
/** @brief Testa a atribuicao: roteiro s3 = s4 / s3 = s3, liberando a arvore antiga. */
void unit_SistemaComposto_assignmentOperator(void);
/** @brief Testa o destrutor: libera a arvore e solta os filhos para outro pai. */
void unit_SistemaComposto_destructor(void);
/** @brief Testa SistemaComposto::adicionar(): folhas, compostos, ciclos e pai unico. */
void unit_SistemaComposto_adicionar(void);
/** @brief Testa SistemaComposto::remover(). */
void unit_SistemaComposto_remover(void);
/** @brief Testa SistemaComposto::numeroDeFilhos(). */
void unit_SistemaComposto_numeroDeFilhos(void);
/** @brief Testa SistemaComposto::filho(). */
void unit_SistemaComposto_filho(void);
/** @brief Testa SistemaComposto::entrar(). */
void unit_SistemaComposto_entrar(void);
/** @brief Testa SistemaComposto::sair(). */
void unit_SistemaComposto_sair(void);
/** @brief Testa SistemaComposto::publicarOferta(). */
void unit_SistemaComposto_publicarOferta(void);
/** @brief Testa SistemaComposto::consultarOfertas(), inclusive em arvore profunda. */
void unit_SistemaComposto_consultarOfertas(void);
/** @brief Testa SistemaComposto::detalhesOferta(). */
void unit_SistemaComposto_detalhesOferta(void);
/** @brief Testa SistemaComposto::reservar(), inclusive em arvore profunda e concorrencia. */
void unit_SistemaComposto_reservar(void);
/** @brief Testa SistemaComposto::cancelarReserva(). */
void unit_SistemaComposto_cancelarReserva(void);
/** @brief Testa SistemaComposto::minhasReservas(). */
void unit_SistemaComposto_minhasReservas(void);
/** @brief Testa SistemaComposto::permitir(). */
void unit_SistemaComposto_permitir(void);
/** @brief Testa SistemaComposto::listarReservas(). */
void unit_SistemaComposto_listarReservas(void);
/** @brief Testa SistemaComposto::confirmarRetirada(). */
void unit_SistemaComposto_confirmarRetirada(void);
/** @brief Testa SistemaComposto::obterResumo(): soma recursiva dos indicadores. */
void unit_SistemaComposto_obterResumo(void);
/** @brief Testa SistemaComposto::saldoOferta(). */
void unit_SistemaComposto_saldoOferta(void);
/** @brief Testa SistemaComposto::nome(). */
void unit_SistemaComposto_nome(void);
/** @brief Executa todos os testes unitarios de SistemaComposto. */
void run_unit_test_SistemaComposto(void);

#endif
