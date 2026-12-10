/** @file flow.cpp
 * @brief Implementacao da demonstracao e tratamento de falhas (camada de apresentacao).
 */
#include "flow.h"

#include <iomanip>
#include <memory>
#include <string>
#include <ostream>
#include <stdexcept>

void executarDemonstracao(ISistemaSaveFood& sistema, std::ostream& saida) {
    // Todos os servicos sao obtidos pela fabrica e usados pelas interfaces.
    std::unique_ptr<IServicoAutenticacao> autenticacao = FabricaServicos::criarAutenticacao(sistema);
    Sessao gerente;
    Sessao consumidor;
    try {
        if (!autenticacao->entrar("gerente@savefood.demo", "gerente123", gerente) ||
            !autenticacao->entrar("consumidor@savefood.demo", "consumidor123", consumidor)) {
            throw std::runtime_error("Falha ao iniciar as sessoes da demonstracao.");
        }

        auto ofertasGerente = FabricaServicos::criarOfertas(sistema, gerente);
        auto ofertasConsumidor = FabricaServicos::criarOfertas(sistema, consumidor);
        DadosOferta dados{"Marmita do dia", 5, 2.5, 12.0, "18h-19h"};
        Oferta publicada;
        if (!ofertasGerente->publicar(dados, publicada)) {
            throw std::runtime_error("Nao foi possivel publicar a oferta.");
        }

        saida << "Oferta publicada: codigo " << publicada.id() << "\n";
        for (const Oferta& oferta : ofertasConsumidor->consultar(FiltroOferta{"marmita"})) {
            saida << "Catalogo: " << oferta.descricao() << " - "
                  << oferta.quantidadeDisponivel() << " unidades\n";
        }

        Oferta detalhes;
        if (!ofertasConsumidor->detalhes(publicada.id(), detalhes)) {
            throw std::runtime_error("Nao foi possivel consultar os detalhes da oferta.");
        }
        saida << "Detalhes: " << detalhes.descricao() << " - R$ "
              << detalhes.precoUnitario() << " por unidade\n";

        auto reservas = FabricaServicos::criarReservas(sistema, consumidor);
        Reserva criada;
        if (!reservas->reservar(publicada.id(), 2, criada)) {
            throw std::runtime_error("Nao foi possivel efetuar a reserva.");
        }
        saida << "Reserva criada: codigo " << criada.id() << "\n";

        auto retiradas = FabricaServicos::criarRetiradas(sistema, gerente);
        DadosRetirada entrega{2, 1.0, 24.0};
        if (!retiradas->confirmar(criada.id(), entrega)) {
            throw std::runtime_error("Nao foi possivel confirmar a retirada.");
        }

        auto indicadores = FabricaServicos::criarIndicadores(sistema, gerente);
        ResumoIndicadores resumo = indicadores->obterResumo();
        saida << std::fixed << std::setprecision(2);
        saida << "Alimentos aproveitados: " << resumo.pesoAproveitadoKg << " kg\n";
        saida << "Receita bruta recuperada: R$ " << resumo.receitaBrutaReais << "\n";

    } catch (...) {
        // Encerra as sessoes mesmo quando uma etapa da demonstracao falha.
        autenticacao->sair(consumidor);
        autenticacao->sair(gerente);
        throw;
    }
    autenticacao->sair(consumidor);
    autenticacao->sair(gerente);
}

void descreverArvore(const ISistemaSaveFood& sistema, std::ostream& saida, int nivel) {
    saida << std::string(static_cast<std::size_t>(nivel) * 2, ' ') << sistema.nome();
    // Variante segura do Composite: so o composto tem filhos, entao a
    // apresentacao pergunta se o componente e um composto.
    const auto* composto = dynamic_cast<const ISistemaComposto*>(&sistema);
    if (!composto) {
        saida << " [sistema local]\n";
        return;
    }
    const std::size_t n = composto->numeroDeFilhos();
    saida << " [composto, " << n << (n == 1 ? " filho]\n" : " filhos]\n");
    for (std::size_t i = 0; i < composto->numeroDeFilhos(); ++i) {
        descreverArvore(composto->filho(i), saida, nivel + 1);
    }
}

void executarDemonstracaoRede(std::ostream& saida) {
    // Arvore: Rede Minas -> {Ouro Preto -> {Centro, Bauxita}, Mariana -> {Centro}}.
    // Cada sistema local tem os proprios gerentes (prefixo no e-mail); os
    // consumidores sao clientes da rede inteira.
    std::unique_ptr<ISistemaComposto> rede = FabricaSistema::criarSistemaComposto("Rede Minas");
    std::unique_ptr<ISistemaComposto> ouroPreto = FabricaSistema::criarSistemaComposto("Ouro Preto");
    std::unique_ptr<ISistemaComposto> mariana = FabricaSistema::criarSistemaComposto("Mariana");
    std::unique_ptr<ISistemaSaveFood> centro = FabricaSistema::criarSistema("Ouro Preto - Centro", "centro.");
    std::unique_ptr<ISistemaSaveFood> bauxita = FabricaSistema::criarSistema("Ouro Preto - Bauxita", "bauxita.");
    std::unique_ptr<ISistemaSaveFood> marianaCentro = FabricaSistema::criarSistema("Mariana - Centro", "mariana.");
    if (!ouroPreto->adicionar(*centro) || !ouroPreto->adicionar(*bauxita) ||
        !mariana->adicionar(*marianaCentro) || !rede->adicionar(*ouroPreto) ||
        !rede->adicionar(*mariana)) {
        throw std::runtime_error("Nao foi possivel montar a arvore de sistemas.");
    }
    saida << "Arvore de sistemas:\n";
    descreverArvore(*rede, saida, 1);

    // Daqui em diante, tudo acontece pela raiz, como se fosse um unico sistema.
    ISistemaSaveFood& raiz = *rede;
    auto autenticacao = FabricaServicos::criarAutenticacao(raiz);
    Sessao gerenteCentro, gerenteMariana, consumidor;
    if (!autenticacao->entrar("centro.gerente@savefood.demo", "gerente123", gerenteCentro) ||
        !autenticacao->entrar("mariana.gerente@savefood.demo", "gerente123", gerenteMariana) ||
        !autenticacao->entrar("consumidor@savefood.demo", "consumidor123", consumidor)) {
        throw std::runtime_error("Falha ao iniciar as sessoes da demonstracao da rede.");
    }
    try {
        Oferta publicada;
        if (!FabricaServicos::criarOfertas(raiz, gerenteCentro)->publicar(
                DadosOferta{"Marmita do Centro", 5, 2.5, 12.0, "18h-19h"}, publicada) ||
            !FabricaServicos::criarOfertas(raiz, gerenteMariana)->publicar(
                DadosOferta{"Pao de queijo de Mariana", 10, 1.0, 3.0, "8h-9h"}, publicada)) {
            throw std::runtime_error("Nao foi possivel publicar as ofertas na rede.");
        }

        saida << "Catalogo da rede inteira (consumidor conectado na raiz):\n";
        auto ofertasConsumidor = FabricaServicos::criarOfertas(raiz, consumidor);
        int idPaoDeQueijo = 0;
        for (const Oferta& oferta : ofertasConsumidor->consultar(FiltroOferta{})) {
            saida << "  [" << oferta.id() << "] " << oferta.descricao() << " - "
                  << oferta.quantidadeDisponivel() << " unidades\n";
            if (oferta.descricao() == "Pao de queijo de Mariana") {
                idPaoDeQueijo = oferta.id();
            }
        }

        Reserva criada;
        if (!FabricaServicos::criarReservas(raiz, consumidor)->reservar(idPaoDeQueijo, 4, criada)) {
            throw std::runtime_error("Nao foi possivel reservar pela rede.");
        }
        saida << "Reserva " << criada.id() << " criada pela raiz e encaminhada a Mariana\n";

        if (!FabricaServicos::criarRetiradas(raiz, gerenteMariana)->confirmar(
                criada.id(), DadosRetirada{4, 0.4, 12.0})) {
            throw std::runtime_error("Nao foi possivel confirmar a retirada pela rede.");
        }
        ResumoIndicadores resumo = FabricaServicos::criarIndicadores(raiz, gerenteMariana)->obterResumo();
        saida << std::fixed << std::setprecision(2);
        saida << "Indicadores de Mariana vistos pela rede: " << resumo.pesoAproveitadoKg
              << " kg, R$ " << resumo.receitaBrutaReais << "\n";
    } catch (...) {
        autenticacao->sair(consumidor);
        autenticacao->sair(gerenteMariana);
        autenticacao->sair(gerenteCentro);
        throw;
    }
    autenticacao->sair(consumidor);
    autenticacao->sair(gerenteMariana);
    autenticacao->sair(gerenteCentro);
}
