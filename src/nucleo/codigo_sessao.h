/** @file codigo_sessao.h
 * @brief Gerador interno de codigos de sessao (nao exportado).
 *
 * Folhas e compostos usam o mesmo gerador, para que nenhum codigo de
 * sessao se repita no processo: uma sessao aberta em um sistema nunca e
 * aceita por engano em outro.
 */
#ifndef SAVEFOOD_CODIGO_SESSAO_H
#define SAVEFOOD_CODIGO_SESSAO_H

/** @brief Retorna um codigo de sessao novo e unico, ou 0 se os codigos se esgotaram. */
int novoCodigoSessao();

#endif
