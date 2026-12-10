/** @file sistema_composto.h
 * @brief Sistema composto por outros sistemas (padrao Composite), no idioma Handle/Body.
 */
#ifndef SAVEFOOD_SISTEMA_COMPOSTO_H
#define SAVEFOOD_SISTEMA_COMPOSTO_H

#include "sistema_api.h"

#include <cstddef>
#include <string>
#include <vector>

class SistemaCompostoBody;  // definido somente em sistema_composto.cpp

/** @brief Handle do sistema composto (papel "Composite" do padrao).
 *
 * Implementa ISistemaComposto e delega cada operacao ao SistemaCompostoBody.
 * Os filhos podem ser sistemas folha (SistemaSaveFood) ou outros compostos,
 * em qualquer profundidade. Copias do handle compartilham o mesmo composto.
 *
 * - Consultas (consultarOfertas, minhasReservas, listarReservas, obterResumo)
 *   agregam o resultado de todos os filhos em que a sessao e valida.
 * - Operacoes sobre uma oferta ou reserva sao encaminhadas ao filho dono.
 * - Os IDs de ofertas e reservas e as sessoes sao traduzidos em cada nivel:
 *   o composto atribui IDs proprios e guarda a correspondencia com o par
 *   (filho, ID no filho). Como cada nivel traduz apenas o seu pedaco, a
 *   traducao funciona em arvores de qualquer altura.
 * - Ao entrar, o composto autentica o usuario em todos os filhos que o
 *   reconhecem; a sessao devolvida vale para todos eles.
 * - A arvore nao aceita ciclos nem um mesmo sistema em dois compostos.
 */
class SAVEFOOD_NUCLEO_API SistemaComposto : public ISistemaComposto,
                                           public Handle<SistemaCompostoBody> {
public:
    /** @brief Cria um composto vazio chamado "Sistema composto". */
    SistemaComposto();
    /** @brief Cria um composto vazio com o nome informado. */
    explicit SistemaComposto(const std::string& nome);
    /** @brief Construtor de copia: compartilha o body (o mesmo composto). */
    SistemaComposto(const SistemaComposto& outro);
    /** @brief Atribuicao: passa a compartilhar o body de outro. */
    SistemaComposto& operator=(const SistemaComposto& outro);
    /** @brief Destrutor: libera uma referencia ao body. */
    ~SistemaComposto() override;

    // ---- Operacoes de arvore (somente no composto: variante segura) ----
    /** @brief Inclui um filho; recusa ciclos, o proprio composto e sistemas que ja tem pai. */
    bool adicionar(const ISistemaSaveFood& filho) override;
    /** @brief Retira um filho direto, encerrando nele as sessoes abertas pelo composto. */
    bool remover(const ISistemaSaveFood& filho) override;
    /** @brief Quantidade de filhos diretos. */
    std::size_t numeroDeFilhos() const override;
    /** @brief Filho direto na posicao informada; lanca std::out_of_range se nao existir. */
    const ISistemaSaveFood& filho(std::size_t posicao) const override;

    // ---- Operacoes de ISistemaSaveFood (recursivas sobre os filhos) ----
    /** @brief Autentica o usuario em todos os filhos que o reconhecem. */
    Sessao entrar(const std::string& email, const std::string& senha) override;
    /** @brief Encerra a sessao do composto e as sessoes correspondentes nos filhos. */
    bool sair(Sessao& sessao) override;
    /** @brief Publica no unico filho em que a sessao e de gerente; zero se nenhum ou mais de um. */
    int publicarOferta(const Sessao& gerente, const std::string& descricao,
                       int quantidade, double pesoTotalKg, double precoUnitario,
                       const std::string& janelaRetirada,
                       Oferta* ofertaPublicada = nullptr) override;
    /** @brief Une os catalogos de todos os filhos, com IDs deste composto. */
    std::vector<Oferta> consultarOfertas(const Sessao& consumidor,
                                         const std::string& pesquisa = "") const override;
    /** @brief Encaminha ao filho dono da oferta. */
    bool detalhesOferta(const Sessao& usuario, int idOferta, Oferta& oferta) const override;
    /** @brief Encaminha ao filho dono da oferta e traduz o ID da reserva criada. */
    bool reservar(const Sessao& consumidor, int idOferta, int quantidade,
                  int& idReservaCriada, Reserva* reservaCriada = nullptr) override;
    /** @brief Encaminha ao filho dono da reserva. */
    bool cancelarReserva(const Sessao& consumidor, int idReserva) override;
    /** @brief Une as reservas do consumidor em todos os filhos. */
    std::vector<Reserva> minhasReservas(const Sessao& consumidor) const override;
    /** @brief Verdadeiro se algum filho autoriza a sessao com o perfil informado. */
    bool permitir(const Sessao& sessao, Perfil perfil, int idRestaurante = 0) const override;
    /** @brief Une as reservas visiveis ao gerente em todos os filhos. */
    std::vector<Reserva> listarReservas(const Sessao& gerente) const override;
    /** @brief Encaminha ao filho dono da reserva. */
    bool confirmarRetirada(const Sessao& gerente, int idReserva,
                           int quantidadeRetirada, double pesoAproveitadoKg,
                           double valorRecebido) override;
    /** @brief Soma os indicadores de todos os filhos. */
    ResumoIndicadores obterResumo(const Sessao& gerente) const override;
    /** @brief Encaminha ao filho dono da oferta. */
    int saldoOferta(const Sessao& usuario, int idOferta) const override;
    /** @brief Nome do composto. */
    std::string nome() const override;

private:
    friend class SistemaCompostoBody;
    /** @brief Identidade do body, igual para handles que o compartilham. */
    const void* corpo() const;
    /** @brief Marca o composto como filho de outro; false se ja tinha pai. */
    bool vincularPai();
    /** @brief Desfaz o vinculo com o composto pai. */
    void desvincularPai();
    /** @brief Informa se o body indicado esta nesta subarvore (inclusive em niveis profundos). */
    bool contem(const void* corpo) const;
};

#endif
