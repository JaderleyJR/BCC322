/** @file system.cpp
 * @brief Implementacao central das operacoes e validacoes (Handle/Body).
 */
#include "system.h"
#include "codigo_sessao.h"

#include <atomic>

#include <algorithm>
#include <cctype>
#include <utility>
#include <limits>
#include <map>
#include <mutex>

namespace {
std::string paraMinusculas(std::string texto) {
    std::transform(texto.begin(), texto.end(), texto.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return texto;
}
}

int novoCodigoSessao() {
    static std::atomic<int> proximo(1);
    int atual = proximo.load();
    do {
        if (atual == std::numeric_limits<int>::max()) {
            return 0;
        }
    } while (!proximo.compare_exchange_weak(atual, atual + 1));
    return atual;
}

// ============================ Body ============================

/** @brief Body do SistemaSaveFood: dados em memoria, mutex e regras de negocio.
 *
 * Existe somente neste arquivo. Todos os handles SistemaSaveFood copiados
 * de um mesmo original compartilham este body (e, portanto, os mesmos
 * dados e o mesmo mutex). Nenhum metodo devolve handles internos: ofertas
 * e reservas saem sempre como clones, para que quem as recebe nao altere o
 * estado do sistema sem passar pelas validacoes e pela trava.
 */
class SistemaSaveFoodBody : public Body {
public:
    /** @brief Cria o sistema com as contas de demonstracao. */
    SistemaSaveFoodBody() { prepararContasDemo(); }

    /** @brief Define nome e prefixo dos gerentes e recria as contas de demonstracao. */
    void configurar(const std::string& nome, const std::string& prefixoGerentes) {
        nome_ = nome;
        prefixoGerentes_ = prefixoGerentes;
        restaurantes_.clear();
        usuarios_.clear();
        prepararContasDemo();
    }
    /** @brief Nome do sistema. */
    std::string nome() const { return nome_; }
    /** @brief Se ja pertence a um composto. */
    bool temPai() const { return temPai_.load(); }
    /** @brief Marca a pertinencia a um composto; false se ja tinha pai. */
    bool vincularPai() { bool esperado = false; return temPai_.compare_exchange_strong(esperado, true); }
    /** @brief Desfaz a pertinencia a um composto. */
    void desvincularPai() { temPai_ = false; }

    Sessao entrar(const std::string& email, const std::string& senha);
    bool sair(Sessao& sessao);
    int publicarOferta(const Sessao& gerente, const std::string& descricao,
                       int quantidade, double pesoTotalKg, double precoUnitario,
                       const std::string& janelaRetirada, Oferta* ofertaPublicada);
    std::vector<Oferta> consultarOfertas(const Sessao& consumidor, const std::string& pesquisa) const;
    bool detalhesOferta(const Sessao& sessao, int idOferta, Oferta& oferta) const;
    bool reservar(const Sessao& consumidor, int idOferta, int quantidade,
                  int& idReservaCriada, Reserva* reservaCriada);
    bool cancelarReserva(const Sessao& consumidor, int idReserva);
    std::vector<Reserva> minhasReservas(const Sessao& consumidor) const;
    bool permitir(const Sessao& sessao, Perfil perfil, int idRestaurante) const;
    std::vector<Reserva> listarReservas(const Sessao& gerente) const;
    bool confirmarRetirada(const Sessao& gerente, int idReserva, int quantidadeRetirada,
                           double pesoAproveitadoKg, double valorRecebido);
    ResumoIndicadores obterResumo(const Sessao& gerente) const;
    int saldoOferta(const Sessao& sessao, int idOferta) const;

private:
    /** @brief Cria restaurantes e contas ficticias de demonstracao. */
    void prepararContasDemo();
    /** @brief Retorna o usuario de uma sessao valida; chamar com o mutex travado. */
    const Usuario* usuarioDaSessaoSemLock(const Sessao& sessao) const;

    std::string nome_ = "SaveFood";
    std::string prefixoGerentes_;
    std::atomic<bool> temPai_{false};
    /** @brief Protege todas as estruturas abaixo. */
    mutable std::mutex mutex_;
    std::map<int, Restaurante> restaurantes_;
    std::map<int, Usuario> usuarios_;
    std::map<int, Oferta> ofertas_;
    std::map<int, Reserva> reservas_;
    /** @brief Codigo da sessao -> usuario. */
    std::map<int, int> sessoesAtivas_;
    int proximoIdOferta_ = 1;
    int proximoIdReserva_ = 1;
};

void SistemaSaveFoodBody::prepararContasDemo() {
    // Nao ha cadastro aberto na primeira sprint.
    restaurantes_.emplace(1, Restaurante(1, "Restaurante A"));
    restaurantes_.emplace(2, Restaurante(2, "Restaurante B"));
    usuarios_.emplace(1, Usuario(1, prefixoGerentes_ + "gerente@savefood.demo", "gerente123", Perfil::Gerente, 1));
    usuarios_.emplace(2, Usuario(2, "consumidor@savefood.demo", "consumidor123", Perfil::Consumidor, 0));
    usuarios_.emplace(3, Usuario(3, "consumidor2@savefood.demo", "consumidor123", Perfil::Consumidor, 0));
    usuarios_.emplace(4, Usuario(4, prefixoGerentes_ + "gerente2@savefood.demo", "gerente123", Perfil::Gerente, 2));
}

const Usuario* SistemaSaveFoodBody::usuarioDaSessaoSemLock(const Sessao& sessao) const {
    if (!sessao.ativa()) {
        return nullptr;
    }
    auto itSessao = sessoesAtivas_.find(sessao.codigo());
    if (itSessao == sessoesAtivas_.end() || itSessao->second != sessao.idUsuario()) {
        return nullptr;
    }
    auto itUsuario = usuarios_.find(sessao.idUsuario());
    return itUsuario != usuarios_.end() ? &itUsuario->second : nullptr;
}

Sessao SistemaSaveFoodBody::entrar(const std::string& email, const std::string& senha) {
    std::lock_guard<std::mutex> trava(mutex_);
    if (email.empty() || senha.empty()) {
        return Sessao();
    }
    for (const auto& item : usuarios_) {
        if (item.second.email() == email && item.second.conferirSenha(senha)) {
            const int codigo = novoCodigoSessao();
            if (codigo == 0 || !sessoesAtivas_.emplace(codigo, item.first).second) {
                return Sessao();
            }
            return Sessao(codigo, item.first);
        }
    }
    return Sessao();
}

bool SistemaSaveFoodBody::sair(Sessao& sessao) {
    std::lock_guard<std::mutex> trava(mutex_);
    if (!usuarioDaSessaoSemLock(sessao)) {
        return false;
    }
    sessoesAtivas_.erase(sessao.codigo());
    sessao.encerrar();
    return true;
}

int SistemaSaveFoodBody::publicarOferta(const Sessao& gerente, const std::string& descricao,
                                   int quantidade, double pesoTotalKg, double precoUnitario,
                                   const std::string& janelaRetirada,
                                   Oferta* ofertaPublicada) {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(gerente);
    if (!usuario || usuario->perfil() != Perfil::Gerente ||
        restaurantes_.find(usuario->idRestaurante()) == restaurantes_.end()) {
        return 0;
    }
    // Evita exceder o intervalo dos identificadores inteiros.
    if (proximoIdOferta_ == std::numeric_limits<int>::max()) {
        return 0;
    }
    const int id = proximoIdOferta_;
    Oferta oferta(id, usuario->idRestaurante(), descricao, quantidade,
                  pesoTotalKg, precoUnitario, janelaRetirada);
    if (!oferta.valida()) {
        return 0;
    }
    auto insercao = ofertas_.emplace(id, oferta);
    if (!insercao.second) {
        return 0;
    }
    try {
        if (ofertaPublicada) {
            *ofertaPublicada = oferta.clonar();
        }
    } catch (...) {
        // Se o clone do resultado falhar, desfaz a publicacao.
        ofertas_.erase(insercao.first);
        throw;
    }
    ++proximoIdOferta_;
    return id;
}

std::vector<Oferta> SistemaSaveFoodBody::consultarOfertas(const Sessao& consumidor,
                                                      const std::string& pesquisa) const {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(consumidor);
    if (!usuario || usuario->perfil() != Perfil::Consumidor) {
        return {};
    }
    std::vector<Oferta> encontradas;
    const std::string filtro = paraMinusculas(pesquisa);
    for (const auto& item : ofertas_) {
        const Oferta& oferta = item.second;
        if (oferta.ativa() && oferta.quantidadeDisponivel() > 0 &&
            paraMinusculas(oferta.descricao()).find(filtro) != std::string::npos) {
            encontradas.push_back(oferta.clonar());
        }
    }
    return encontradas;
}

bool SistemaSaveFoodBody::detalhesOferta(const Sessao& sessao, int idOferta,
                                    Oferta& oferta) const {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(sessao);
    auto it = ofertas_.find(idOferta);
    if (!usuario || it == ofertas_.end()) {
        return false;
    }
    const Oferta& encontrada = it->second;
    const bool gerenteDono = usuario->perfil() == Perfil::Gerente &&
                              usuario->idRestaurante() == encontrada.idRestaurante();
    const bool consumidor = usuario->perfil() == Perfil::Consumidor &&
                           encontrada.estaAtiva();
    if (!gerenteDono && !consumidor) {
        return false;
    }
    oferta = encontrada.clonar();
    return true;
}

bool SistemaSaveFoodBody::reservar(const Sessao& consumidor, int idOferta, int quantidade,
                               int& idReservaCriada, Reserva* reservaCriada) {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(consumidor);
    auto itOferta = ofertas_.find(idOferta);
    if (!usuario || usuario->perfil() != Perfil::Consumidor ||
        itOferta == ofertas_.end() || !itOferta->second.estaAtiva() ||
        quantidade <= 0 ||
        quantidade > itOferta->second.quantidadeDisponivel()) {
        return false;
    }

    // A gravacao e a baixa do saldo ficam na mesma regiao critica.
    if (proximoIdReserva_ == std::numeric_limits<int>::max()) {
        return false;
    }
    const int id = proximoIdReserva_;
    if (!reservas_.emplace(id, Reserva(id, idOferta, usuario->id(), quantidade)).second) {
        return false;
    }
    if (!itOferta->second.reservar(quantidade)) {
        reservas_.erase(id);
        return false;
    }
    ++proximoIdReserva_;
    idReservaCriada = id;
    if (reservaCriada) {
        *reservaCriada = reservas_.at(id).clonar();
    }
    return true;
}

bool SistemaSaveFoodBody::cancelarReserva(const Sessao& consumidor, int idReserva) {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(consumidor);
    auto itReserva = reservas_.find(idReserva);
    if (!usuario || usuario->perfil() != Perfil::Consumidor ||
        itReserva == reservas_.end()) {
        return false;
    }
    Reserva& reserva = itReserva->second;
    if (reserva.idConsumidor() != usuario->id() ||
        reserva.situacao() != EstadoReserva::Pendente) {
        return false;
    }
    auto itOferta = ofertas_.find(reserva.idOferta());
    if (itOferta == ofertas_.end()) {
        return false;
    }

    // Trabalha com um clone da reserva (com Handle/Body uma copia simples
    // compartilharia o body): se a restauracao falhar,
    // nem a situacao original nem o estoque serao alterados.
    Reserva cancelada = reserva.clonar();
    if (!cancelada.cancelar() ||
        !itOferta->second.restaurarDisponibilidade(reserva.quantidadeReservada())) {
        return false;
    }
    reserva = cancelada;
    return true;
}

std::vector<Reserva> SistemaSaveFoodBody::minhasReservas(const Sessao& consumidor) const {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(consumidor);
    std::vector<Reserva> encontradas;
    if (!usuario || usuario->perfil() != Perfil::Consumidor) {
        return encontradas;
    }
    for (const auto& item : reservas_) {
        if (item.second.idConsumidor() == usuario->id()) {
            encontradas.push_back(item.second.clonar());
        }
    }
    return encontradas;
}

bool SistemaSaveFoodBody::permitir(const Sessao& sessao, Perfil perfil,
                               int idRestaurante) const {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(sessao);
    return usuario && usuario->perfil() == perfil &&
           (idRestaurante == 0 ||
            (perfil == Perfil::Gerente && usuario->idRestaurante() == idRestaurante));
}

std::vector<Reserva> SistemaSaveFoodBody::listarReservas(const Sessao& gerente) const {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(gerente);
    if (!usuario || usuario->perfil() != Perfil::Gerente) {
        return {};
    }
    std::vector<Reserva> encontradas;
    for (const auto& item : reservas_) {
        auto itOferta = ofertas_.find(item.second.idOferta());
        if (itOferta != ofertas_.end() &&
            itOferta->second.idRestaurante() == usuario->idRestaurante()) {
            encontradas.push_back(item.second.clonar());
        }
    }
    return encontradas;
}

bool SistemaSaveFoodBody::confirmarRetirada(const Sessao& gerente, int idReserva,
                                        int quantidadeRetirada, double pesoAproveitadoKg,
                                        double valorRecebido) {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(gerente);
    auto itReserva = reservas_.find(idReserva);
    if (!usuario || usuario->perfil() != Perfil::Gerente ||
        itReserva == reservas_.end()) {
        return false;
    }
    auto itOferta = ofertas_.find(itReserva->second.idOferta());
    if (itOferta == ofertas_.end() ||
        itOferta->second.idRestaurante() != usuario->idRestaurante()) {
        return false;
    }
    return itReserva->second.confirmarRetirada(quantidadeRetirada,
                                             pesoAproveitadoKg, valorRecebido);
}

ResumoIndicadores SistemaSaveFoodBody::obterResumo(const Sessao& gerente) const {
    std::lock_guard<std::mutex> trava(mutex_);
    ResumoIndicadores resumo;
    const Usuario* usuario = usuarioDaSessaoSemLock(gerente);
    if (!usuario || usuario->perfil() != Perfil::Gerente) {
        return resumo;
    }
    for (const auto& item : reservas_) {
        const Reserva& reserva = item.second;
        if (!reserva.retiradaConfirmada()) {
            continue;
        }
        auto itOferta = ofertas_.find(reserva.idOferta());
        if (itOferta != ofertas_.end() &&
            itOferta->second.idRestaurante() == usuario->idRestaurante()) {
            resumo.pesoAproveitadoKg +=
                reserva.pesoAproveitadoKg();
            resumo.receitaBrutaReais += reserva.valorRecebido();
        }
    }
    return resumo;
}

int SistemaSaveFoodBody::saldoOferta(const Sessao& sessao, int idOferta) const {
    std::lock_guard<std::mutex> trava(mutex_);
    const Usuario* usuario = usuarioDaSessaoSemLock(sessao);
    auto itOferta = ofertas_.find(idOferta);
    if (!usuario || itOferta == ofertas_.end()) {
        return -1;
    }
    if (usuario->perfil() == Perfil::Gerente &&
        usuario->idRestaurante() != itOferta->second.idRestaurante()) {
        return -1;
    }
    return itOferta->second.quantidadeDisponivel();
}

// =========================== Handle ===========================
// Definidos aqui porque so neste arquivo o body e um tipo completo.

SistemaSaveFood::SistemaSaveFood() = default;
SistemaSaveFood::SistemaSaveFood(const std::string& nome, const std::string& prefixoGerentes) {
    pImpl_->configurar(nome, prefixoGerentes);
}
SistemaSaveFood::SistemaSaveFood(const SistemaSaveFood& outro)
    : ISistemaSaveFood(outro), Handle<SistemaSaveFoodBody>(outro) {}
SistemaSaveFood& SistemaSaveFood::operator=(const SistemaSaveFood& outro) {
    ISistemaSaveFood::operator=(outro);
    Handle<SistemaSaveFoodBody>::operator=(outro);
    return *this;
}
SistemaSaveFood::~SistemaSaveFood() = default;

Sessao SistemaSaveFood::entrar(const std::string& email, const std::string& senha) {
    return pImpl_->entrar(email, senha);
}
bool SistemaSaveFood::sair(Sessao& sessao) { return pImpl_->sair(sessao); }
int SistemaSaveFood::publicarOferta(const Sessao& gerente, const std::string& descricao,
                                   int quantidade, double pesoTotalKg, double precoUnitario,
                                   const std::string& janelaRetirada, Oferta* ofertaPublicada) {
    return pImpl_->publicarOferta(gerente, descricao, quantidade, pesoTotalKg, precoUnitario,
                                  janelaRetirada, ofertaPublicada);
}
std::vector<Oferta> SistemaSaveFood::consultarOfertas(const Sessao& consumidor,
                                                      const std::string& pesquisa) const {
    return pImpl_->consultarOfertas(consumidor, pesquisa);
}
bool SistemaSaveFood::detalhesOferta(const Sessao& sessao, int idOferta, Oferta& oferta) const {
    return pImpl_->detalhesOferta(sessao, idOferta, oferta);
}
bool SistemaSaveFood::reservar(const Sessao& consumidor, int idOferta, int quantidade,
                               int& idReservaCriada, Reserva* reservaCriada) {
    return pImpl_->reservar(consumidor, idOferta, quantidade, idReservaCriada, reservaCriada);
}
bool SistemaSaveFood::cancelarReserva(const Sessao& consumidor, int idReserva) {
    return pImpl_->cancelarReserva(consumidor, idReserva);
}
std::vector<Reserva> SistemaSaveFood::minhasReservas(const Sessao& consumidor) const {
    return pImpl_->minhasReservas(consumidor);
}
bool SistemaSaveFood::permitir(const Sessao& sessao, Perfil perfil, int idRestaurante) const {
    return pImpl_->permitir(sessao, perfil, idRestaurante);
}
std::vector<Reserva> SistemaSaveFood::listarReservas(const Sessao& gerente) const {
    return pImpl_->listarReservas(gerente);
}
bool SistemaSaveFood::confirmarRetirada(const Sessao& gerente, int idReserva,
                                        int quantidadeRetirada, double pesoAproveitadoKg,
                                        double valorRecebido) {
    return pImpl_->confirmarRetirada(gerente, idReserva, quantidadeRetirada,
                                     pesoAproveitadoKg, valorRecebido);
}
ResumoIndicadores SistemaSaveFood::obterResumo(const Sessao& gerente) const {
    return pImpl_->obterResumo(gerente);
}
int SistemaSaveFood::saldoOferta(const Sessao& sessao, int idOferta) const {
    return pImpl_->saldoOferta(sessao, idOferta);
}
std::string SistemaSaveFood::nome() const { return pImpl_->nome(); }
const void* SistemaSaveFood::corpo() const { return pImpl_; }
bool SistemaSaveFood::temPai() const { return pImpl_->temPai(); }
bool SistemaSaveFood::vincularPai() { return pImpl_->vincularPai(); }
void SistemaSaveFood::desvincularPai() { pImpl_->desvincularPai(); }
