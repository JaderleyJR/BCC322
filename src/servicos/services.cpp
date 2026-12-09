/** @file services.cpp
 * @brief Implementacao dos servicos no idioma Handle/Body.
 *
 * Os bodies abaixo existem somente neste arquivo: guardam o estado do
 * servico e executam as operacoes; os handles apenas delegam.
 */
#include "services.h"

// ---------------- ServicoAutenticacao ----------------

/** @brief Body de ServicoAutenticacao: estado e implementacao das operacoes. */
class ServicoAutenticacaoBody : public Body {
public:
    /** @brief Vincula o body ao sistema. */
    void ligar(ISistemaSaveFood& sistema) { sistema_ = &sistema; }
    /** @brief Valida credenciais e abre uma sessao; credenciais invalidas nao autenticam. */
    bool entrar(const std::string& email, const std::string& senha, Sessao& sessao) {
        if (!sistema_) {
            sessao = Sessao();
            return false;
        }
        sessao = sistema_->entrar(email, senha);
        return sessao.autenticada();
    }
    /** @brief Encerra uma sessao de acesso ao sistema. */
    void sair(Sessao& sessao) {
        if (sistema_) {
            sistema_->sair(sessao);
        }
    }
private:
    /** @brief Ponteiro nao proprietario para o sistema compartilhado. */
    ISistemaSaveFood* sistema_ = nullptr;
};

ServicoAutenticacao::ServicoAutenticacao() = default;
ServicoAutenticacao::ServicoAutenticacao(ISistemaSaveFood& sistema) { pImpl_->ligar(sistema); }
ServicoAutenticacao::ServicoAutenticacao(const ServicoAutenticacao& outro)
    : IServicoAutenticacao(outro), Handle<ServicoAutenticacaoBody>(outro) {}
ServicoAutenticacao& ServicoAutenticacao::operator=(const ServicoAutenticacao& outro) {
    IServicoAutenticacao::operator=(outro);
    Handle<ServicoAutenticacaoBody>::operator=(outro);
    return *this;
}
ServicoAutenticacao::~ServicoAutenticacao() = default;
bool ServicoAutenticacao::entrar(const std::string& email, const std::string& senha, Sessao& sessao) {
    return pImpl_->entrar(email, senha, sessao);
}
void ServicoAutenticacao::sair(Sessao& sessao) {
    pImpl_->sair(sessao);
}

// ---------------- ServicoAcesso ----------------

/** @brief Body de ServicoAcesso: estado e implementacao das operacoes. */
class ServicoAcessoBody : public Body {
public:
    /** @brief Vincula o body ao sistema. */
    void ligar(const ISistemaSaveFood& sistema) { sistema_ = &sistema; }
    /** @brief Verifica sessao, perfil e, quando informado, restaurante de vinculo. */
    bool permitir(const Sessao& sessao, Papel papel, int idRestaurante) const {
        return sistema_ && sistema_->permitir(sessao, papel, idRestaurante);
    }
private:
    /** @brief Ponteiro nao proprietario para o sistema compartilhado. */
    const ISistemaSaveFood* sistema_ = nullptr;
};

ServicoAcesso::ServicoAcesso() = default;
ServicoAcesso::ServicoAcesso(const ISistemaSaveFood& sistema) { pImpl_->ligar(sistema); }
ServicoAcesso::ServicoAcesso(const ServicoAcesso& outro)
    : IServicoAcesso(outro), Handle<ServicoAcessoBody>(outro) {}
ServicoAcesso& ServicoAcesso::operator=(const ServicoAcesso& outro) {
    IServicoAcesso::operator=(outro);
    Handle<ServicoAcessoBody>::operator=(outro);
    return *this;
}
ServicoAcesso::~ServicoAcesso() = default;
bool ServicoAcesso::permitir(const Sessao& sessao, Papel papel, int idRestaurante) const {
    return pImpl_->permitir(sessao, papel, idRestaurante);
}

// ---------------- ServicoOfertas ----------------

/** @brief Body de ServicoOfertas: estado e implementacao das operacoes. */
class ServicoOfertasBody : public Body {
public:
    /** @brief Vincula o body ao sistema e a sessao. */
    void ligar(ISistemaSaveFood& sistema, const Sessao& sessao) { sistema_ = &sistema; sessao_ = sessao; }
    /** @brief Publica oferta comercial com os dados informados pelo gerente. */
    bool publicar(const DadosOferta& dados, Oferta& oferta) {
        if (!sistema_) return false;
        return sistema_->publicarOferta(sessao_, dados.descricao, dados.quantidade,
                                        dados.pesoTotalKg, dados.precoUnitario,
                                        dados.janelaRetirada, &oferta) > 0;
    }
    /** @brief Pesquisa ofertas disponiveis pelo termo informado. */
    Colecao<Oferta> consultar(const FiltroOferta& filtro) const {
        return sistema_ ? sistema_->consultarOfertas(sessao_, filtro.termo) : Colecao<Oferta>{};
    }
    /** @brief Retorna detalhes de uma oferta acessivel sem alterar dados. */
    bool detalhes(int idOferta, Oferta& oferta) const {
        return sistema_ && sistema_->detalhesOferta(sessao_, idOferta, oferta);
    }
private:
    /** @brief Ponteiro nao proprietario para o sistema compartilhado. */
    ISistemaSaveFood* sistema_ = nullptr;
    /** @brief Sessao com a qual o servico atua. */
    Sessao sessao_;
};

ServicoOfertas::ServicoOfertas() = default;
ServicoOfertas::ServicoOfertas(ISistemaSaveFood& sistema, const Sessao& sessao) {
    pImpl_->ligar(sistema, sessao);
}
ServicoOfertas::ServicoOfertas(const ServicoOfertas& outro)
    : IServicoOfertas(outro), Handle<ServicoOfertasBody>(outro) {}
ServicoOfertas& ServicoOfertas::operator=(const ServicoOfertas& outro) {
    IServicoOfertas::operator=(outro);
    Handle<ServicoOfertasBody>::operator=(outro);
    return *this;
}
ServicoOfertas::~ServicoOfertas() = default;
bool ServicoOfertas::publicar(const DadosOferta& dados, Oferta& oferta) {
    return pImpl_->publicar(dados, oferta);
}
Colecao<Oferta> ServicoOfertas::consultar(const FiltroOferta& filtro) const {
    return pImpl_->consultar(filtro);
}
bool ServicoOfertas::detalhes(int idOferta, Oferta& oferta) const {
    return pImpl_->detalhes(idOferta, oferta);
}

// ---------------- ServicoReservas ----------------

/** @brief Body de ServicoReservas: estado e implementacao das operacoes. */
class ServicoReservasBody : public Body {
public:
    /** @brief Vincula o body ao sistema e a sessao. */
    void ligar(ISistemaSaveFood& sistema, const Sessao& sessao) { sistema_ = &sistema; sessao_ = sessao; }
    /** @brief Solicita reserva de unidades; retorna false se a operacao for recusada. */
    bool reservar(int idOferta, int quantidade, Reserva& reserva) {
        int idReserva = 0;
        return sistema_ && sistema_->reservar(sessao_, idOferta, quantidade, idReserva, &reserva);
    }
    /** @brief Cancela uma reserva pendente; retorna false se a operacao for recusada. */
    bool cancelar(int idReserva) {
        return sistema_ && sistema_->cancelarReserva(sessao_, idReserva);
    }
    /** @brief Lista apenas reservas pertencentes ao consumidor autenticado. */
    Colecao<Reserva> minhasReservas() const {
        return sistema_ ? sistema_->minhasReservas(sessao_) : Colecao<Reserva>{};
    }
private:
    /** @brief Ponteiro nao proprietario para o sistema compartilhado. */
    ISistemaSaveFood* sistema_ = nullptr;
    /** @brief Sessao com a qual o servico atua. */
    Sessao sessao_;
};

ServicoReservas::ServicoReservas() = default;
ServicoReservas::ServicoReservas(ISistemaSaveFood& sistema, const Sessao& sessao) {
    pImpl_->ligar(sistema, sessao);
}
ServicoReservas::ServicoReservas(const ServicoReservas& outro)
    : IServicoReservas(outro), Handle<ServicoReservasBody>(outro) {}
ServicoReservas& ServicoReservas::operator=(const ServicoReservas& outro) {
    IServicoReservas::operator=(outro);
    Handle<ServicoReservasBody>::operator=(outro);
    return *this;
}
ServicoReservas::~ServicoReservas() = default;
bool ServicoReservas::reservar(int idOferta, int quantidade, Reserva& reserva) {
    return pImpl_->reservar(idOferta, quantidade, reserva);
}
bool ServicoReservas::cancelar(int idReserva) {
    return pImpl_->cancelar(idReserva);
}
Colecao<Reserva> ServicoReservas::minhasReservas() const {
    return pImpl_->minhasReservas();
}

// ---------------- ServicoRetiradas ----------------

/** @brief Body de ServicoRetiradas: estado e implementacao das operacoes. */
class ServicoRetiradasBody : public Body {
public:
    /** @brief Vincula o body ao sistema e a sessao. */
    void ligar(ISistemaSaveFood& sistema, const Sessao& sessao) { sistema_ = &sistema; sessao_ = sessao; }
    /** @brief Lista reservas do estabelecimento vinculado ao gerente. */
    Colecao<Reserva> listar() const {
        return sistema_ ? sistema_->listarReservas(sessao_) : Colecao<Reserva>{};
    }
    /** @brief Confirma a retirada de uma reserva do restaurante autorizado. */
    bool confirmar(int idReserva, const DadosRetirada& dados) {
        return sistema_ && sistema_->confirmarRetirada(sessao_, idReserva, dados.quantidadeEntregue,
                                                       dados.pesoAproveitadoKg, dados.valorRecebido);
    }
private:
    /** @brief Ponteiro nao proprietario para o sistema compartilhado. */
    ISistemaSaveFood* sistema_ = nullptr;
    /** @brief Sessao com a qual o servico atua. */
    Sessao sessao_;
};

ServicoRetiradas::ServicoRetiradas() = default;
ServicoRetiradas::ServicoRetiradas(ISistemaSaveFood& sistema, const Sessao& sessao) {
    pImpl_->ligar(sistema, sessao);
}
ServicoRetiradas::ServicoRetiradas(const ServicoRetiradas& outro)
    : IServicoRetiradas(outro), Handle<ServicoRetiradasBody>(outro) {}
ServicoRetiradas& ServicoRetiradas::operator=(const ServicoRetiradas& outro) {
    IServicoRetiradas::operator=(outro);
    Handle<ServicoRetiradasBody>::operator=(outro);
    return *this;
}
ServicoRetiradas::~ServicoRetiradas() = default;
Colecao<Reserva> ServicoRetiradas::listar() const {
    return pImpl_->listar();
}
bool ServicoRetiradas::confirmar(int idReserva, const DadosRetirada& dados) {
    return pImpl_->confirmar(idReserva, dados);
}

// ---------------- ServicoIndicadores ----------------

/** @brief Body de ServicoIndicadores: estado e implementacao das operacoes. */
class ServicoIndicadoresBody : public Body {
public:
    /** @brief Vincula o body ao sistema e a sessao. */
    void ligar(ISistemaSaveFood& sistema, const Sessao& sessao) { sistema_ = &sistema; sessao_ = sessao; }
    /** @brief Soma peso e receita de retiradas confirmadas do restaurante autorizado. */
    ResumoIndicadores obterResumo() const {
        return sistema_ ? sistema_->obterResumo(sessao_) : ResumoIndicadores{};
    }
private:
    /** @brief Ponteiro nao proprietario para o sistema compartilhado. */
    ISistemaSaveFood* sistema_ = nullptr;
    /** @brief Sessao com a qual o servico atua. */
    Sessao sessao_;
};

ServicoIndicadores::ServicoIndicadores() = default;
ServicoIndicadores::ServicoIndicadores(ISistemaSaveFood& sistema, const Sessao& sessao) {
    pImpl_->ligar(sistema, sessao);
}
ServicoIndicadores::ServicoIndicadores(const ServicoIndicadores& outro)
    : IServicoIndicadores(outro), Handle<ServicoIndicadoresBody>(outro) {}
ServicoIndicadores& ServicoIndicadores::operator=(const ServicoIndicadores& outro) {
    IServicoIndicadores::operator=(outro);
    Handle<ServicoIndicadoresBody>::operator=(outro);
    return *this;
}
ServicoIndicadores::~ServicoIndicadores() = default;
ResumoIndicadores ServicoIndicadores::obterResumo() const {
    return pImpl_->obterResumo();
}

