/** @file system.h
 * @brief Implementacao concreta do nucleo no idioma Handle/Body.
 */
#ifndef SAVEFOOD_SYSTEM_H
#define SAVEFOOD_SYSTEM_H

#include "sistema_api.h"

#include <string>
#include <vector>

class SistemaSaveFoodBody;  // definido somente em system.cpp

/** @brief Handle da implementacao em memoria de ISistemaSaveFood.
 *
 * Aplica o template Handle/Body: esta classe implementa a interface
 * ISistemaSaveFood e apenas delega cada operacao ao SistemaSaveFoodBody,
 * que guarda os dados, o mutex e as regras. Copias do handle compartilham
 * o mesmo sistema. Camadas superiores devem usar FabricaSistema::criarSistema();
 * a classe permanece exportada para os testes unitarios de caixa-branca.
 */
class SAVEFOOD_NUCLEO_API SistemaSaveFood : public ISistemaSaveFood,
                                           public Handle<SistemaSaveFoodBody> {
public:
    /** @brief Cria um novo body com as contas de demonstracao (nome "SaveFood"). */
    SistemaSaveFood();
    /** @brief Cria um sistema folha com nome e prefixo dos e-mails dos gerentes de demonstracao. */
    explicit SistemaSaveFood(const std::string& nome, const std::string& prefixoGerentes = "");
    /** @brief Construtor de copia: compartilha o body (o mesmo sistema). */
    SistemaSaveFood(const SistemaSaveFood& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    SistemaSaveFood& operator=(const SistemaSaveFood& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~SistemaSaveFood() override;

    /** @brief Valida credenciais e abre uma sessao; credenciais invalidas nao autenticam. */
    Sessao entrar(const std::string& email, const std::string& senha) override;
    /** @brief Encerra uma sessao de acesso ao sistema. */
    bool sair(Sessao& sessao) override;
    /** @brief Publica oferta de gerente autorizado; retorna ID positivo ou zero em caso de recusa. */
    int publicarOferta(const Sessao& gerente, const std::string& descricao,
                       int quantidade, double pesoTotalKg, double precoUnitario,
                       const std::string& janelaRetirada,
                       Oferta* ofertaPublicada = nullptr) override;
    /** @brief Lista clones das ofertas ativas e disponiveis que correspondem ao filtro. */
    std::vector<Oferta> consultarOfertas(const Sessao& consumidor,
                                         const std::string& pesquisa = "") const override;
    /** @brief Entrega um clone de uma oferta acessivel ao usuario, sem alterar o estoque. */
    bool detalhesOferta(const Sessao& usuario, int idOferta, Oferta& oferta) const override;
    /** @brief Solicita reserva de unidades; retorna false se a operacao for recusada. */
    bool reservar(const Sessao& consumidor, int idOferta, int quantidade,
                  int& idReservaCriada, Reserva* reservaCriada = nullptr) override;
    /** @brief Cancela reserva do titular e restaura o saldo uma unica vez. */
    bool cancelarReserva(const Sessao& consumidor, int idReserva) override;
    /** @brief Lista clones das reservas do consumidor autenticado. */
    std::vector<Reserva> minhasReservas(const Sessao& consumidor) const override;
    /** @brief Verifica sessao, perfil e, quando informado, restaurante de vinculo. */
    bool permitir(const Sessao& sessao, Perfil perfil, int idRestaurante = 0) const override;
    /** @brief Lista clones das reservas do restaurante do gerente autenticado. */
    std::vector<Reserva> listarReservas(const Sessao& gerente) const override;
    /** @brief Registra uma retirada integral, com peso e valor positivos e finitos. */
    bool confirmarRetirada(const Sessao& gerente, int idReserva,
                           int quantidadeRetirada, double pesoAproveitadoKg,
                           double valorRecebido) override;
    /** @brief Soma peso e receita de retiradas confirmadas do restaurante autorizado. */
    ResumoIndicadores obterResumo(const Sessao& gerente) const override;
    /** @brief Retorna o saldo da oferta ou -1 se inexistente ou inacessivel. */
    int saldoOferta(const Sessao& usuario, int idOferta) const override;
    /** @brief Nome do sistema. */
    std::string nome() const override;

private:
    friend class SistemaCompostoBody;
    /** @brief Identidade do body, igual para handles que o compartilham (uso do composto). */
    const void* corpo() const;
    /** @brief Informa se o sistema ja e filho de algum composto (uso do composto). */
    bool temPai() const;
    /** @brief Marca o sistema como filho de um composto; false se ja tinha pai (operacao atomica). */
    bool vincularPai();
    /** @brief Desfaz o vinculo com o composto pai. */
    void desvincularPai();
};

#endif
