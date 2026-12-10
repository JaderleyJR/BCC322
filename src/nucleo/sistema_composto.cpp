/** @file sistema_composto.cpp
 * @brief Implementacao do SistemaComposto (Composite) no idioma Handle/Body.
 */
#include "sistema_composto.h"
#include "system.h"
#include "codigo_sessao.h"

#include <atomic>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <utility>

// ============================ Body ============================

/** @brief Body do SistemaComposto: filhos, sessoes e tabelas de traducao de IDs.
 *
 * Existe somente neste arquivo. Cada filho e guardado como um handle
 * (copia que compartilha o body do sistema adicionado), entao a contagem
 * de referencias do template mantem o filho vivo enquanto pertencer a
 * arvore. Como a arvore nao tem ciclos, destruir a raiz libera tudo.
 *
 * Trava: cada composto tem o seu mutex e, com ele travado, chama os filhos
 * (que travam os proprios). As travas sao sempre obtidas de cima para baixo
 * e a arvore e aciclica, entao nao ha espera circular.
 */
class SistemaCompostoBody : public Body {
public:
    /** @brief Encerra nos filhos as sessoes abertas pelo composto e libera os filhos. */
    ~SistemaCompostoBody() override {
        for (auto& sessao : sessoes_) {
            for (auto& item : sessao.second) {
                auto itFilho = filhos_.find(item.first);
                if (itFilho != filhos_.end()) {
                    itFilho->second.sistema->sair(item.second);
                }
            }
        }
        for (auto& item : filhos_) {
            desvincular(item.second);
        }
    }

    /** @brief Define o nome. */
    void configurar(const std::string& nome) { nome_ = nome; }
    /** @brief Nome do composto. */
    std::string nome() const { return nome_; }
    /** @brief Marca a pertinencia a um composto pai; false se ja tinha pai. */
    bool vincularPai() { bool esperado = false; return temPai_.compare_exchange_strong(esperado, true); }
    /** @brief Desfaz a pertinencia a um composto pai. */
    void desvincularPai() { temPai_ = false; }

    /** @brief Busca recursiva: o body indicado esta nesta subarvore? */
    bool contemCorpo(const void* corpo) const {
        std::lock_guard<std::mutex> trava(mutex_);
        for (const auto& item : filhos_) {
            const Filho& f = item.second;
            if (f.corpo == corpo || (f.composto && f.composto->contem(corpo))) {
                return true;
            }
        }
        return false;
    }

    /** @brief Inclui um filho, recusando ciclos e sistemas que ja tem pai. */
    bool adicionar(const ISistemaSaveFood& filho, const void* meuCorpo) {
        Filho novo;
        if (const auto* folha = dynamic_cast<const SistemaSaveFood*>(&filho)) {
            auto copia = std::make_unique<SistemaSaveFood>(*folha);  // compartilha o body
            novo.folha = copia.get();
            novo.corpo = folha->corpo();
            novo.sistema = std::move(copia);
        } else if (const auto* composto = dynamic_cast<const SistemaComposto*>(&filho)) {
            if (composto->corpo() == meuCorpo) {
                return false;                      // o composto nao contem a si mesmo
            }
            // Ciclo: o novo filho ja contem este composto em algum nivel.
            // A verificacao e feita sem travar este composto, porque ela
            // percorre a subarvore do filho e poderia chegar ate aqui.
            if (composto->contem(meuCorpo)) {
                return false;
            }
            auto copia = std::make_unique<SistemaComposto>(*composto);
            novo.composto = copia.get();
            novo.corpo = composto->corpo();
            novo.sistema = std::move(copia);
        } else {
            return false;                          // implementacao desconhecida
        }
        // Um sistema so pode ter um pai: evita contar o mesmo sistema duas
        // vezes nos totais e impede ciclos formados por caminhos diferentes.
        const bool vinculado = novo.folha ? novo.folha->vincularPai() : novo.composto->vincularPai();
        if (!vinculado) {
            return false;
        }
        std::lock_guard<std::mutex> trava(mutex_);
        filhos_.emplace(proximoIdFilho_++, std::move(novo));
        return true;
    }

    /** @brief Retira um filho direto e descarta tudo o que se referia a ele. */
    bool remover(const ISistemaSaveFood& filho) {
        const void* corpo = nullptr;
        if (const auto* folha = dynamic_cast<const SistemaSaveFood*>(&filho)) {
            corpo = folha->corpo();
        } else if (const auto* composto = dynamic_cast<const SistemaComposto*>(&filho)) {
            corpo = composto->corpo();
        } else {
            return false;
        }
        std::lock_guard<std::mutex> trava(mutex_);
        for (auto it = filhos_.begin(); it != filhos_.end(); ++it) {
            if (it->second.corpo != corpo) {
                continue;
            }
            const int idFilho = it->first;
            for (auto& sessao : sessoes_) {
                auto itSessao = sessao.second.find(idFilho);
                if (itSessao != sessao.second.end()) {
                    it->second.sistema->sair(itSessao->second);
                    sessao.second.erase(itSessao);
                }
            }
            esquecerTraducoes(idFilho, ofertaLocal_, ofertaGlobal_);
            esquecerTraducoes(idFilho, reservaLocal_, reservaGlobal_);
            desvincular(it->second);
            filhos_.erase(it);
            return true;
        }
        return false;
    }

    /** @brief Quantidade de filhos diretos. */
    std::size_t numeroDeFilhos() const {
        std::lock_guard<std::mutex> trava(mutex_);
        return filhos_.size();
    }

    /** @brief Filho direto na posicao informada. */
    const ISistemaSaveFood& filho(std::size_t posicao) const {
        std::lock_guard<std::mutex> trava(mutex_);
        if (posicao >= filhos_.size()) {
            throw std::out_of_range("SistemaComposto::filho: posicao inexistente");
        }
        return *std::next(filhos_.begin(), static_cast<long>(posicao))->second.sistema;
    }

    /** @brief Autentica nos filhos que reconhecem o usuario e abre uma sessao propria. */
    Sessao entrar(const std::string& email, const std::string& senha) {
        std::lock_guard<std::mutex> trava(mutex_);
        if (email.empty() || senha.empty()) {
            return Sessao();
        }
        std::map<int, Sessao> obtidas;
        for (auto& item : filhos_) {
            Sessao s = item.second.sistema->entrar(email, senha);
            if (s.ativa()) {
                obtidas.emplace(item.first, s);
            }
        }
        if (obtidas.empty()) {
            return Sessao();
        }
        const int codigo = novoCodigoSessao();
        if (codigo == 0) {
            for (auto& item : obtidas) {
                filhos_.at(item.first).sistema->sair(item.second);
            }
            return Sessao();
        }
        sessoes_.emplace(codigo, std::move(obtidas));
        return Sessao(codigo, 0);
    }

    /** @brief Encerra a sessao no composto e nos filhos. */
    bool sair(Sessao& sessao) {
        std::lock_guard<std::mutex> trava(mutex_);
        if (!sessao.ativa()) {
            return false;
        }
        auto it = sessoes_.find(sessao.codigo());
        if (it == sessoes_.end()) {
            return false;
        }
        for (auto& item : it->second) {
            auto itFilho = filhos_.find(item.first);
            if (itFilho != filhos_.end()) {
                itFilho->second.sistema->sair(item.second);
            }
        }
        sessoes_.erase(it);
        sessao.encerrar();
        return true;
    }

    /** @brief Publica no unico filho em que a sessao e de gerente. */
    int publicarOferta(const Sessao& gerente, const std::string& descricao, int quantidade,
                       double pesoTotalKg, double precoUnitario,
                       const std::string& janelaRetirada, Oferta* ofertaPublicada) {
        std::lock_guard<std::mutex> trava(mutex_);
        const auto* minhas = sessoesDe(gerente);
        if (!minhas) {
            return 0;
        }
        int alvo = 0;
        for (const auto& item : *minhas) {
            auto itFilho = filhos_.find(item.first);
            if (itFilho != filhos_.end() &&
                itFilho->second.sistema->permitir(item.second, Perfil::Gerente)) {
                if (alvo != 0) {
                    return 0;   // gerente em mais de um filho: destino ambiguo
                }
                alvo = item.first;
            }
        }
        if (alvo == 0) {
            return 0;
        }
        Oferta local;
        const int idLocal = filhos_.at(alvo).sistema->publicarOferta(
            minhas->at(alvo), descricao, quantidade, pesoTotalKg, precoUnitario,
            janelaRetirada, &local);
        if (idLocal <= 0) {
            return 0;
        }
        const int idGlobal = traduzirParaGlobal(alvo, idLocal, ofertaLocal_, ofertaGlobal_, proximoIdOferta_);
        if (ofertaPublicada) {
            *ofertaPublicada = comIdGlobal(local, idGlobal);
        }
        return idGlobal;
    }

    /** @brief Une os catalogos dos filhos. */
    std::vector<Oferta> consultarOfertas(const Sessao& consumidor, const std::string& pesquisa) const {
        std::lock_guard<std::mutex> trava(mutex_);
        std::vector<Oferta> todas;
        const auto* minhas = sessoesDe(consumidor);
        if (!minhas) {
            return todas;
        }
        for (const auto& item : *minhas) {
            auto itFilho = filhos_.find(item.first);
            if (itFilho == filhos_.end()) {
                continue;
            }
            for (const Oferta& local : itFilho->second.sistema->consultarOfertas(item.second, pesquisa)) {
                const int idGlobal = traduzirParaGlobal(item.first, local.id(), ofertaLocal_,
                                                        ofertaGlobal_, proximoIdOferta_);
                todas.push_back(comIdGlobal(local, idGlobal));
            }
        }
        return todas;
    }

    /** @brief Encaminha ao filho dono da oferta. */
    bool detalhesOferta(const Sessao& usuario, int idOferta, Oferta& oferta) const {
        std::lock_guard<std::mutex> trava(mutex_);
        Destino d = localizar(usuario, idOferta, ofertaLocal_);
        Oferta local;
        if (!d.sistema || !d.sistema->detalhesOferta(*d.sessao, d.idLocal, local)) {
            return false;
        }
        oferta = comIdGlobal(local, idOferta);
        return true;
    }

    /** @brief Encaminha a reserva ao filho dono da oferta. */
    bool reservar(const Sessao& consumidor, int idOferta, int quantidade,
                  int& idReservaCriada, Reserva* reservaCriada) {
        std::lock_guard<std::mutex> trava(mutex_);
        Destino d = localizar(consumidor, idOferta, ofertaLocal_);
        if (!d.sistema) {
            return false;
        }
        Reserva local;
        int idLocal = 0;
        if (!d.sistema->reservar(*d.sessao, d.idLocal, quantidade, idLocal, &local)) {
            return false;
        }
        const int idGlobal = traduzirParaGlobal(d.idFilho, idLocal, reservaLocal_, reservaGlobal_,
                                                proximoIdReserva_);
        idReservaCriada = idGlobal;
        if (reservaCriada) {
            *reservaCriada = comIdGlobal(local, idGlobal, d.idFilho);
        }
        return true;
    }

    /** @brief Encaminha o cancelamento ao filho dono da reserva. */
    bool cancelarReserva(const Sessao& consumidor, int idReserva) {
        std::lock_guard<std::mutex> trava(mutex_);
        Destino d = localizar(consumidor, idReserva, reservaLocal_);
        return d.sistema && d.sistema->cancelarReserva(*d.sessao, d.idLocal);
    }

    /** @brief Une as reservas do consumidor. */
    std::vector<Reserva> minhasReservas(const Sessao& consumidor) const {
        return unirReservas(consumidor, false);
    }

    /** @brief Algum filho autoriza a sessao? */
    bool permitir(const Sessao& sessao, Perfil perfil, int idRestaurante) const {
        std::lock_guard<std::mutex> trava(mutex_);
        const auto* minhas = sessoesDe(sessao);
        if (!minhas) {
            return false;
        }
        for (const auto& item : *minhas) {
            auto itFilho = filhos_.find(item.first);
            if (itFilho != filhos_.end() &&
                itFilho->second.sistema->permitir(item.second, perfil, idRestaurante)) {
                return true;
            }
        }
        return false;
    }

    /** @brief Une as reservas visiveis ao gerente. */
    std::vector<Reserva> listarReservas(const Sessao& gerente) const {
        return unirReservas(gerente, true);
    }

    /** @brief Encaminha a confirmacao ao filho dono da reserva. */
    bool confirmarRetirada(const Sessao& gerente, int idReserva, int quantidadeRetirada,
                           double pesoAproveitadoKg, double valorRecebido) {
        std::lock_guard<std::mutex> trava(mutex_);
        Destino d = localizar(gerente, idReserva, reservaLocal_);
        return d.sistema && d.sistema->confirmarRetirada(*d.sessao, d.idLocal, quantidadeRetirada,
                                                         pesoAproveitadoKg, valorRecebido);
    }

    /** @brief Soma os indicadores dos filhos. */
    ResumoIndicadores obterResumo(const Sessao& gerente) const {
        std::lock_guard<std::mutex> trava(mutex_);
        ResumoIndicadores total;
        const auto* minhas = sessoesDe(gerente);
        if (!minhas) {
            return total;
        }
        for (const auto& item : *minhas) {
            auto itFilho = filhos_.find(item.first);
            if (itFilho == filhos_.end()) {
                continue;
            }
            ResumoIndicadores parcial = itFilho->second.sistema->obterResumo(item.second);
            total.pesoAproveitadoKg += parcial.pesoAproveitadoKg;
            total.receitaBrutaReais += parcial.receitaBrutaReais;
        }
        return total;
    }

    /** @brief Encaminha a consulta de saldo ao filho dono da oferta. */
    int saldoOferta(const Sessao& usuario, int idOferta) const {
        std::lock_guard<std::mutex> trava(mutex_);
        Destino d = localizar(usuario, idOferta, ofertaLocal_);
        return d.sistema ? d.sistema->saldoOferta(*d.sessao, d.idLocal) : -1;
    }

private:
    /** @brief Um filho e o seu tipo concreto (para identidade e vinculo com o pai). */
    struct Filho {
        /** @brief Handle que compartilha o body do sistema adicionado. */
        std::unique_ptr<ISistemaSaveFood> sistema;
        /** @brief O mesmo objeto, quando e folha. */
        SistemaSaveFood* folha = nullptr;
        /** @brief O mesmo objeto, quando e composto. */
        SistemaComposto* composto = nullptr;
        /** @brief Identidade do body do filho. */
        const void* corpo = nullptr;
    };
    /** @brief (ID do filho, ID dentro do filho). */
    using Chave = std::pair<int, int>;

    /** @brief Para onde encaminhar uma operacao. */
    struct Destino {
        ISistemaSaveFood* sistema = nullptr;
        const Sessao* sessao = nullptr;
        int idFilho = 0;
        int idLocal = 0;
    };

    static void desvincular(Filho& f) {
        if (f.folha) {
            f.folha->desvincularPai();
        } else if (f.composto) {
            f.composto->desvincularPai();
        }
    }

    /** @brief Sessoes nos filhos que correspondem a uma sessao do composto (trava ja obtida). */
    const std::map<int, Sessao>* sessoesDe(const Sessao& sessao) const {
        if (!sessao.ativa()) {
            return nullptr;
        }
        auto it = sessoes_.find(sessao.codigo());
        return it != sessoes_.end() ? &it->second : nullptr;
    }

    /** @brief Devolve o ID deste composto para (filho, ID local), criando-o na primeira vez. */
    static int traduzirParaGlobal(int idFilho, int idLocal, std::map<int, Chave>& paraLocal,
                                  std::map<Chave, int>& paraGlobal, int& proximo) {
        const Chave chave(idFilho, idLocal);
        auto it = paraGlobal.find(chave);
        if (it != paraGlobal.end()) {
            return it->second;
        }
        const int idGlobal = proximo++;
        paraGlobal.emplace(chave, idGlobal);
        paraLocal.emplace(idGlobal, chave);
        return idGlobal;
    }

    /** @brief Remove as traducoes que apontam para um filho retirado. */
    static void esquecerTraducoes(int idFilho, std::map<int, Chave>& paraLocal,
                                  std::map<Chave, int>& paraGlobal) {
        for (auto it = paraLocal.begin(); it != paraLocal.end();) {
            if (it->second.first == idFilho) {
                paraGlobal.erase(it->second);
                it = paraLocal.erase(it);
            } else {
                ++it;
            }
        }
    }

    /** @brief Acha o filho dono de um ID e a sessao do usuario nesse filho (trava ja obtida). */
    Destino localizar(const Sessao& sessao, int idGlobal, const std::map<int, Chave>& paraLocal) const {
        Destino d;
        const auto* minhas = sessoesDe(sessao);
        auto itId = paraLocal.find(idGlobal);
        if (!minhas || itId == paraLocal.end()) {
            return d;
        }
        auto itSessao = minhas->find(itId->second.first);
        auto itFilho = filhos_.find(itId->second.first);
        if (itSessao == minhas->end() || itFilho == filhos_.end()) {
            return d;
        }
        d.sistema = itFilho->second.sistema.get();
        d.sessao = &itSessao->second;
        d.idFilho = itId->second.first;
        d.idLocal = itId->second.second;
        return d;
    }

    /** @brief Oferta igual a do filho, mas com o ID deste composto. */
    static Oferta comIdGlobal(const Oferta& local, int idGlobal) {
        Oferta traduzida(idGlobal, local.idRestaurante(), local.descricao(), local.quantidadeTotal(),
                         local.pesoPorUnidadeKg() * local.quantidadeTotal(), local.precoUnitario(),
                         local.janelaRetirada());
        const int reservadas = local.quantidadeTotal() - local.quantidadeDisponivel();
        if (reservadas > 0) {
            traduzida.reservar(reservadas);
        }
        return traduzida;
    }

    /** @brief Reserva igual a do filho, com IDs (da reserva e da oferta) deste composto. */
    Reserva comIdGlobal(const Reserva& local, int idGlobal, int idFilho) const {
        const int idOferta = traduzirParaGlobal(idFilho, local.idOferta(), ofertaLocal_,
                                                ofertaGlobal_, proximoIdOferta_);
        Reserva traduzida(idGlobal, idOferta, local.idConsumidor(), local.quantidadeReservada());
        if (local.situacao() == EstadoReserva::Cancelada) {
            traduzida.cancelar();
        } else if (local.situacao() == EstadoReserva::Retirada) {
            traduzida.confirmarRetirada(local.quantidadeRetirada(), local.pesoAproveitadoKg(),
                                        local.valorRecebido());
        }
        return traduzida;
    }

    /** @brief Une reservas de todos os filhos (do consumidor ou do gerente). */
    std::vector<Reserva> unirReservas(const Sessao& sessao, bool comoGerente) const {
        std::lock_guard<std::mutex> trava(mutex_);
        std::vector<Reserva> todas;
        const auto* minhas = sessoesDe(sessao);
        if (!minhas) {
            return todas;
        }
        for (const auto& item : *minhas) {
            auto itFilho = filhos_.find(item.first);
            if (itFilho == filhos_.end()) {
                continue;
            }
            ISistemaSaveFood& s = *itFilho->second.sistema;
            for (const Reserva& local : comoGerente ? s.listarReservas(item.second)
                                                    : s.minhasReservas(item.second)) {
                const int idGlobal = traduzirParaGlobal(item.first, local.id(), reservaLocal_,
                                                        reservaGlobal_, proximoIdReserva_);
                todas.push_back(comIdGlobal(local, idGlobal, item.first));
            }
        }
        return todas;
    }

    std::string nome_ = "Sistema composto";
    std::atomic<bool> temPai_{false};
    /** @brief Protege todas as estruturas abaixo. */
    mutable std::mutex mutex_;
    /** @brief Filhos diretos, na ordem de inclusao. */
    std::map<int, Filho> filhos_;
    int proximoIdFilho_ = 1;
    /** @brief Codigo da sessao do composto -> (ID do filho -> sessao no filho). */
    std::map<int, std::map<int, Sessao>> sessoes_;
    // Traducao de IDs (mutable: consultas atribuem IDs a itens vistos pela primeira vez).
    mutable std::map<int, Chave> ofertaLocal_;
    mutable std::map<Chave, int> ofertaGlobal_;
    mutable int proximoIdOferta_ = 1;
    mutable std::map<int, Chave> reservaLocal_;
    mutable std::map<Chave, int> reservaGlobal_;
    mutable int proximoIdReserva_ = 1;
};

// =========================== Handle ===========================
// Definidos aqui porque so neste arquivo o body e um tipo completo.

SistemaComposto::SistemaComposto() = default;
SistemaComposto::SistemaComposto(const std::string& nome) { pImpl_->configurar(nome); }
SistemaComposto::SistemaComposto(const SistemaComposto& outro)
    : ISistemaComposto(outro), Handle<SistemaCompostoBody>(outro) {}
SistemaComposto& SistemaComposto::operator=(const SistemaComposto& outro) {
    ISistemaComposto::operator=(outro);
    Handle<SistemaCompostoBody>::operator=(outro);
    return *this;
}
SistemaComposto::~SistemaComposto() = default;

bool SistemaComposto::adicionar(const ISistemaSaveFood& filho) { return pImpl_->adicionar(filho, pImpl_); }
bool SistemaComposto::remover(const ISistemaSaveFood& filho) { return pImpl_->remover(filho); }
std::size_t SistemaComposto::numeroDeFilhos() const { return pImpl_->numeroDeFilhos(); }
const ISistemaSaveFood& SistemaComposto::filho(std::size_t posicao) const { return pImpl_->filho(posicao); }

Sessao SistemaComposto::entrar(const std::string& email, const std::string& senha) {
    return pImpl_->entrar(email, senha);
}
bool SistemaComposto::sair(Sessao& sessao) { return pImpl_->sair(sessao); }
int SistemaComposto::publicarOferta(const Sessao& gerente, const std::string& descricao,
                                    int quantidade, double pesoTotalKg, double precoUnitario,
                                    const std::string& janelaRetirada, Oferta* ofertaPublicada) {
    return pImpl_->publicarOferta(gerente, descricao, quantidade, pesoTotalKg, precoUnitario,
                                  janelaRetirada, ofertaPublicada);
}
std::vector<Oferta> SistemaComposto::consultarOfertas(const Sessao& consumidor,
                                                      const std::string& pesquisa) const {
    return pImpl_->consultarOfertas(consumidor, pesquisa);
}
bool SistemaComposto::detalhesOferta(const Sessao& usuario, int idOferta, Oferta& oferta) const {
    return pImpl_->detalhesOferta(usuario, idOferta, oferta);
}
bool SistemaComposto::reservar(const Sessao& consumidor, int idOferta, int quantidade,
                               int& idReservaCriada, Reserva* reservaCriada) {
    return pImpl_->reservar(consumidor, idOferta, quantidade, idReservaCriada, reservaCriada);
}
bool SistemaComposto::cancelarReserva(const Sessao& consumidor, int idReserva) {
    return pImpl_->cancelarReserva(consumidor, idReserva);
}
std::vector<Reserva> SistemaComposto::minhasReservas(const Sessao& consumidor) const {
    return pImpl_->minhasReservas(consumidor);
}
bool SistemaComposto::permitir(const Sessao& sessao, Perfil perfil, int idRestaurante) const {
    return pImpl_->permitir(sessao, perfil, idRestaurante);
}
std::vector<Reserva> SistemaComposto::listarReservas(const Sessao& gerente) const {
    return pImpl_->listarReservas(gerente);
}
bool SistemaComposto::confirmarRetirada(const Sessao& gerente, int idReserva,
                                        int quantidadeRetirada, double pesoAproveitadoKg,
                                        double valorRecebido) {
    return pImpl_->confirmarRetirada(gerente, idReserva, quantidadeRetirada,
                                     pesoAproveitadoKg, valorRecebido);
}
ResumoIndicadores SistemaComposto::obterResumo(const Sessao& gerente) const {
    return pImpl_->obterResumo(gerente);
}
int SistemaComposto::saldoOferta(const Sessao& usuario, int idOferta) const {
    return pImpl_->saldoOferta(usuario, idOferta);
}
std::string SistemaComposto::nome() const { return pImpl_->nome(); }

const void* SistemaComposto::corpo() const { return pImpl_; }
bool SistemaComposto::vincularPai() { return pImpl_->vincularPai(); }
void SistemaComposto::desvincularPai() { pImpl_->desvincularPai(); }
bool SistemaComposto::contem(const void* corpo) const { return pImpl_->contemCorpo(corpo); }
