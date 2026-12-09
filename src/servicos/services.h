/** @file services.h
 * @brief Implementacoes concretas dos servicos da API no idioma Handle/Body.
 *
 * Cada Servico* e um handle: implementa a interface IServico* e herda de
 * Handle<Servico*Body>, delegando cada operacao ao body. Os bodies, que
 * guardam o ponteiro (nao proprietario) para o sistema e a sessao, existem
 * somente em services.cpp. Copias de um servico compartilham o mesmo body.
 *
 * Camadas superiores devem criar os servicos pela FabricaServicos e usa-los
 * pelas interfaces de servicos_api.h. As classes permanecem exportadas para
 * que os testes unitarios as exercitem diretamente.
 */
#ifndef SAVEFOOD_SERVICES_H
#define SAVEFOOD_SERVICES_H

#include "servicos_api.h"

#include <string>

class ServicoAutenticacaoBody;
class ServicoAcessoBody;
class ServicoOfertasBody;
class ServicoReservasBody;
class ServicoRetiradasBody;
class ServicoIndicadoresBody;

/** @brief Handle do servico IServicoAutenticacao: delega ao body. */
class SAVEFOOD_SERVICOS_API ServicoAutenticacao : public IServicoAutenticacao,
                                         public Handle<ServicoAutenticacaoBody> {
public:
    /** @brief Construtor padrao: servico sem sistema (recusa todas as operacoes). */
    ServicoAutenticacao();
    /** @brief Vincula o servico ao sistema compartilhado, sem assumir sua propriedade. */
    explicit ServicoAutenticacao(ISistemaSaveFood& sistema);
    /** @brief Construtor de copia: compartilha o body do original. */
    ServicoAutenticacao(const ServicoAutenticacao& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    ServicoAutenticacao& operator=(const ServicoAutenticacao& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~ServicoAutenticacao() override;

    /** @brief Valida credenciais e abre uma sessao; credenciais invalidas nao autenticam. */
    bool entrar(const std::string& email, const std::string& senha, Sessao& sessao) override;
    /** @brief Encerra uma sessao de acesso ao sistema. */
    void sair(Sessao& sessao) override;
};

/** @brief Handle do servico IServicoAcesso: delega ao body. */
class SAVEFOOD_SERVICOS_API ServicoAcesso : public IServicoAcesso,
                                         public Handle<ServicoAcessoBody> {
public:
    /** @brief Construtor padrao: servico sem sistema (recusa todas as operacoes). */
    ServicoAcesso();
    /** @brief Vincula o servico ao sistema compartilhado, sem assumir sua propriedade. */
    explicit ServicoAcesso(const ISistemaSaveFood& sistema);
    /** @brief Construtor de copia: compartilha o body do original. */
    ServicoAcesso(const ServicoAcesso& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    ServicoAcesso& operator=(const ServicoAcesso& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~ServicoAcesso() override;

    /** @brief Verifica sessao, perfil e, quando informado, restaurante de vinculo. */
    bool permitir(const Sessao& sessao, Papel papel, int idRestaurante = 0) const override;
};

/** @brief Handle do servico IServicoOfertas: delega ao body. */
class SAVEFOOD_SERVICOS_API ServicoOfertas : public IServicoOfertas,
                                         public Handle<ServicoOfertasBody> {
public:
    /** @brief Construtor padrao: servico sem sistema (recusa todas as operacoes). */
    ServicoOfertas();
    /** @brief Vincula o servico ao sistema e a sessao, sem assumir a propriedade do sistema. */
    ServicoOfertas(ISistemaSaveFood& sistema, const Sessao& sessao);
    /** @brief Construtor de copia: compartilha o body do original. */
    ServicoOfertas(const ServicoOfertas& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    ServicoOfertas& operator=(const ServicoOfertas& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~ServicoOfertas() override;

    /** @brief Publica oferta comercial com os dados informados pelo gerente. */
    bool publicar(const DadosOferta& dados, Oferta& oferta) override;
    /** @brief Pesquisa ofertas disponiveis pelo termo informado. */
    Colecao<Oferta> consultar(const FiltroOferta& filtro) const override;
    /** @brief Retorna detalhes de uma oferta acessivel sem alterar dados. */
    bool detalhes(int idOferta, Oferta& oferta) const override;
};

/** @brief Handle do servico IServicoReservas: delega ao body. */
class SAVEFOOD_SERVICOS_API ServicoReservas : public IServicoReservas,
                                         public Handle<ServicoReservasBody> {
public:
    /** @brief Construtor padrao: servico sem sistema (recusa todas as operacoes). */
    ServicoReservas();
    /** @brief Vincula o servico ao sistema e a sessao, sem assumir a propriedade do sistema. */
    ServicoReservas(ISistemaSaveFood& sistema, const Sessao& sessao);
    /** @brief Construtor de copia: compartilha o body do original. */
    ServicoReservas(const ServicoReservas& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    ServicoReservas& operator=(const ServicoReservas& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~ServicoReservas() override;

    /** @brief Solicita reserva de unidades; retorna false se a operacao for recusada. */
    bool reservar(int idOferta, int quantidade, Reserva& reserva) override;
    /** @brief Cancela uma reserva pendente; retorna false se a operacao for recusada. */
    bool cancelar(int idReserva) override;
    /** @brief Lista apenas reservas pertencentes ao consumidor autenticado. */
    Colecao<Reserva> minhasReservas() const override;
};

/** @brief Handle do servico IServicoRetiradas: delega ao body. */
class SAVEFOOD_SERVICOS_API ServicoRetiradas : public IServicoRetiradas,
                                         public Handle<ServicoRetiradasBody> {
public:
    /** @brief Construtor padrao: servico sem sistema (recusa todas as operacoes). */
    ServicoRetiradas();
    /** @brief Vincula o servico ao sistema e a sessao, sem assumir a propriedade do sistema. */
    ServicoRetiradas(ISistemaSaveFood& sistema, const Sessao& sessao);
    /** @brief Construtor de copia: compartilha o body do original. */
    ServicoRetiradas(const ServicoRetiradas& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    ServicoRetiradas& operator=(const ServicoRetiradas& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~ServicoRetiradas() override;

    /** @brief Lista reservas do estabelecimento vinculado ao gerente. */
    Colecao<Reserva> listar() const override;
    /** @brief Confirma a retirada de uma reserva do restaurante autorizado. */
    bool confirmar(int idReserva, const DadosRetirada& dados) override;
};

/** @brief Handle do servico IServicoIndicadores: delega ao body. */
class SAVEFOOD_SERVICOS_API ServicoIndicadores : public IServicoIndicadores,
                                         public Handle<ServicoIndicadoresBody> {
public:
    /** @brief Construtor padrao: servico sem sistema (recusa todas as operacoes). */
    ServicoIndicadores();
    /** @brief Vincula o servico ao sistema e a sessao, sem assumir a propriedade do sistema. */
    ServicoIndicadores(ISistemaSaveFood& sistema, const Sessao& sessao);
    /** @brief Construtor de copia: compartilha o body do original. */
    ServicoIndicadores(const ServicoIndicadores& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    ServicoIndicadores& operator=(const ServicoIndicadores& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~ServicoIndicadores() override;

    /** @brief Soma peso e receita de retiradas confirmadas do restaurante autorizado. */
    ResumoIndicadores obterResumo() const override;
};

#endif
