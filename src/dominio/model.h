/** @file model.h
 * @brief Classes do dominio, perfis e estados.
 *
 * Todas as classes concretas do dominio seguem o idioma Handle/Body
 * (Bridge), com o template de handleBody.h: a classe publicada aqui e o
 * handle, que apenas delega; o estado e a logica ficam no body, declarado
 * somente em model.cpp e, portanto, invisivel fora do componente.
 *
 * Copiar ou atribuir um handle NAO copia os dados: os dois handles passam a
 * compartilhar o mesmo body (contagem de referencias). Para obter uma copia
 * independente de Oferta ou Reserva use clonar().
 */
#ifndef SAVEFOOD_MODEL_H
#define SAVEFOOD_MODEL_H

#include "../exportacao.h"
#include "handleBody.h"

#include <string>

/** @brief Perfis de acesso ao sistema. */
enum class Perfil { Gerente, Consumidor };
using Papel = Perfil;

/** @brief Estados de uma reserva: pendente, cancelada ou retirada. */
enum class EstadoReserva { Pendente, Cancelada, Retirada };

// Bodies: definidos apenas em model.cpp.
class RestauranteBody;
class UsuarioBody;
class SessaoBody;
class OfertaBody;
class ReservaBody;

/** @brief Estabelecimento responsavel pelas ofertas comerciais (handle). */
class SAVEFOOD_DOMINIO_API Restaurante : public Handle<RestauranteBody> {
public:
    /** @brief Construtor padrao: cria um body vazio. */
    Restaurante();
    /** @brief Constroi o objeto com os dados informados. */
    Restaurante(int id, const std::string& nome);
    /** @brief Construtor de copia: compartilha o body do original. */
    Restaurante(const Restaurante& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    Restaurante& operator=(const Restaurante& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~Restaurante() override;
    /** @brief Retorna o identificador do registro. */
    int id() const;
    /** @brief Retorna o nome do restaurante. */
    const std::string& nome() const;
};

/** @brief Conta de gerente ou consumidor, com credenciais de demonstracao (handle). */
class SAVEFOOD_DOMINIO_API Usuario : public Handle<UsuarioBody> {
public:
    /** @brief Construtor padrao: cria um body vazio. */
    Usuario();
    /** @brief Constroi o objeto com os dados informados. */
    Usuario(int id, const std::string& email, const std::string& senha,
            Perfil perfil, int idRestaurante);
    /** @brief Construtor de copia: compartilha o body do original. */
    Usuario(const Usuario& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    Usuario& operator=(const Usuario& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~Usuario() override;
    /** @brief Retorna o identificador do registro. */
    int id() const;
    /** @brief Retorna o email da conta. */
    const std::string& email() const;
    /** @brief Retorna o perfil do usuario. */
    Perfil perfil() const;
    /** @brief Retorna o identificador do restaurante de vinculo. */
    int idRestaurante() const;
    /** @brief Compara a senha informada com o hash de demonstracao. */
    bool conferirSenha(const std::string& senha) const;
};

class SistemaSaveFoodBody;
class SistemaCompostoBody;

/** @brief Identificacao temporaria de um usuario autenticado (handle).
 *
 * Somente o nucleo (sistemas folha e compostos) cria sessoes validas. Como todas as copias de uma
 * sessao compartilham o mesmo body, encerrar a sessao a desativa em
 * todas as copias.
 */
class SAVEFOOD_DOMINIO_API Sessao : public Handle<SessaoBody> {
    friend class SistemaSaveFoodBody;
    friend class SistemaCompostoBody;
    /** @brief Cria uma sessao ativa (uso exclusivo do nucleo). */
    Sessao(int codigo, int idUsuario);
    /** @brief Codigo da sessao (uso exclusivo do nucleo). */
    int codigo() const;
    /** @brief Usuario associado (uso exclusivo do nucleo). */
    int idUsuario() const;
    /** @brief Marca a sessao como encerrada em todas as copias (uso exclusivo do nucleo). */
    void encerrar();
public:
    /** @brief Construtor padrao: sessao inativa. */
    Sessao();
    /** @brief Construtor de copia: compartilha o body do original. */
    Sessao(const Sessao& outra);
    /** @brief Atribuicao: passa a compartilhar o body de outra. */
    Sessao& operator=(const Sessao& outra);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~Sessao() override;
    /** @brief Informa se o objeto esta marcado como ativo. */
    bool ativa() const;
    /** @brief Informa o estado local da sessao; o sistema valida seu codigo nas operacoes. */
    bool autenticada() const;
};

/** @brief Lote comercial com quantidade, peso, preco e janela de retirada (handle). */
class SAVEFOOD_DOMINIO_API Oferta : public Handle<OfertaBody> {
public:
    /** @brief Construtor padrao: cria um body vazio. */
    Oferta();
    /** @brief Constroi o objeto com os dados informados. */
    Oferta(int id, int idRestaurante, const std::string& descricao,
           int quantidade, double pesoTotalKg, double precoUnitario,
           const std::string& janelaRetirada);
    /** @brief Construtor de copia: compartilha o body do original. */
    Oferta(const Oferta& outra);
    /** @brief Atribuicao: passa a compartilhar o body de outra. */
    Oferta& operator=(const Oferta& outra);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~Oferta() override;
    /** @brief Cria um novo handle com um body proprio e os mesmos dados (copia independente). */
    Oferta clonar() const;
    /** @brief Verifica identificadores, quantidade, peso, preco, descricao e janela. */
    bool valida() const;
    /** @brief Solicita reserva de unidades; retorna false se a operacao for recusada.
     * @param quantidade Unidades solicitadas.
     * @return true se o saldo foi reduzido; false sem alteracao.
     */
    bool reservar(int quantidade);
    /** @brief Devolve unidades ao estoque sem exceder a quantidade inicial.
     * @param quantidade Unidades devolvidas.
     * @return true se o saldo foi recomposto; false sem alteracao.
     */
    bool restaurarDisponibilidade(int quantidade);
    /** @brief Retorna o identificador do registro. */
    int id() const;
    /** @brief Retorna o identificador do restaurante de vinculo. */
    int idRestaurante() const;
    /** @brief Retorna a descricao da oferta. */
    const std::string& descricao() const;
    /** @brief Retorna a quantidade inicial do lote. */
    int quantidadeTotal() const;
    /** @brief Retorna o saldo atual do lote. */
    int quantidadeDisponivel() const;
    /** @brief Retorna a estimativa de peso por unidade, em kg. */
    double pesoPorUnidadeKg() const;
    /** @brief Retorna o preco unitario em reais. */
    double precoUnitario() const;
    /** @brief Retorna o horario de retirada. */
    const std::string& janelaRetirada() const;
    /** @brief Informa se o objeto esta marcado como ativo. */
    bool ativa() const;
    /** @brief Informa se a oferta esta ativa e possui saldo positivo. */
    bool estaAtiva() const;
};

/** @brief Reserva de unidades de uma oferta e registro da eventual retirada (handle). */
class SAVEFOOD_DOMINIO_API Reserva : public Handle<ReservaBody> {
public:
    /** @brief Construtor padrao: cria um body vazio. */
    Reserva();
    /** @brief Constroi o objeto com os dados informados. */
    Reserva(int id, int idOferta, int idConsumidor, int quantidade);
    /** @brief Construtor de copia: compartilha o body do original. */
    Reserva(const Reserva& outra);
    /** @brief Atribuicao: passa a compartilhar o body de outra. */
    Reserva& operator=(const Reserva& outra);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~Reserva() override;
    /** @brief Cria um novo handle com um body proprio e os mesmos dados (copia independente). */
    Reserva clonar() const;
    /** @brief Cancela uma reserva pendente; retorna false se a operacao for recusada. */
    bool cancelar();
    /** @brief Registra uma retirada integral, com peso e valor positivos e finitos.
     * @param quantidadeRetirada Unidades entregues, iguais a quantidade reservada.
     * @param pesoAproveitadoKg Peso efetivo em kg.
     * @param valorRecebido Valor pago em reais.
     * @return true se confirmada; false sem alterar a reserva.
     */
    bool confirmarRetirada(int quantidadeRetirada, double pesoAproveitadoKg,
                           double valorRecebido);
    /** @brief Retorna o identificador do registro. */
    int id() const;
    /** @brief Retorna a oferta associada. */
    int idOferta() const;
    /** @brief Retorna o titular da reserva. */
    int idConsumidor() const;
    /** @brief Retorna a quantidade reservada. */
    int quantidadeReservada() const;
    /** @brief Retorna a quantidade entregue. */
    int quantidadeRetirada() const;
    /** @brief Retorna o valor recebido em reais. */
    double valorRecebido() const;
    /** @brief Retorna o peso entregue em kg. */
    double pesoAproveitadoKg() const;
    /** @brief Informa se a reserva foi retirada. */
    bool retiradaConfirmada() const;
    /** @brief Retorna o estado da reserva. */
    EstadoReserva situacao() const;
};

/** @brief Totais de peso e receita de retiradas confirmadas.
 *
 * Estrutura de dados simples (dois campos publicos, sem comportamento):
 * nao ha implementacao a esconder, por isso nao usa Handle/Body.
 */
struct SAVEFOOD_DOMINIO_API ResumoIndicadores {
    /** @brief Peso aproveitado em kg. */
    double pesoAproveitadoKg = 0.0;
    /** @brief Receita bruta em reais. */
    double receitaBrutaReais = 0.0;
    /** @brief Construtor padrao. */
    ResumoIndicadores() = default;
    /** @brief Construtor de copia. */
    ResumoIndicadores(const ResumoIndicadores& outro) = default;
    /** @brief Operador de atribuicao por copia. */
    ResumoIndicadores& operator=(const ResumoIndicadores& outro) = default;
    /** @brief Destrutor. */
    ~ResumoIndicadores() = default;
};

#endif
