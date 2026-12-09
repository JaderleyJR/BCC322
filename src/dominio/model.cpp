/** @file model.cpp
 * @brief Implementacao das classes do dominio no idioma Handle/Body.
 *
 * Cada classe XBody (derivada de Body) guarda o estado e implementa as
 * regras; a classe X (derivada de Handle<XBody>) apenas delega a pImpl_.
 * Os bodies existem somente neste arquivo: quem usa o componente de
 * dominio conhece apenas os handles.
 */
#include "model.h"

#include <cmath>
#include <functional>

namespace {
// Hash ilustrativo para contas ficticias. Nao usar em producao.
std::size_t resumirSenhaDemo(const std::string& senha) {
    return std::hash<std::string>{}("savefood-demo-" + senha);
}

bool temTexto(const std::string& texto) {
    return texto.find_first_not_of(" \t\r\n") != std::string::npos;
}
}

// =========================== Bodies ===========================

/** @brief Body de Restaurante: estado e implementacao. */
class RestauranteBody : public Body {
public:
    /** @brief Define os dados do restaurante. */
    void definir(int id, const std::string& nome) { id_ = id; nome_ = nome; }
    /** @brief Identificador. */
    int id() const { return id_; }
    /** @brief Nome. */
    const std::string& nome() const { return nome_; }
private:
    int id_ = 0;
    std::string nome_;
};

/** @brief Body de Usuario: estado e implementacao. */
class UsuarioBody : public Body {
public:
    /** @brief Define os dados da conta, guardando apenas o hash da senha. */
    void definir(int id, const std::string& email, const std::string& senha,
                 Perfil perfil, int idRestaurante) {
        id_ = id;
        email_ = email;
        resumoSenha_ = resumirSenhaDemo(senha);
        perfil_ = perfil;
        idRestaurante_ = idRestaurante;
    }
    /** @brief Identificador. */
    int id() const { return id_; }
    /** @brief Email. */
    const std::string& email() const { return email_; }
    /** @brief Perfil. */
    Perfil perfil() const { return perfil_; }
    /** @brief Restaurante de vinculo. */
    int idRestaurante() const { return idRestaurante_; }
    /** @brief Confere a senha pelo hash. */
    bool conferirSenha(const std::string& senha) const {
        return resumoSenha_ == resumirSenhaDemo(senha);
    }
private:
    int id_ = 0;
    std::string email_;
    std::size_t resumoSenha_ = 0;
    Perfil perfil_ = Perfil::Consumidor;
    int idRestaurante_ = 0;
};

/** @brief Body de Sessao: estado e implementacao. */
class SessaoBody : public Body {
public:
    /** @brief Ativa a sessao com o codigo e o usuario informados. */
    void abrir(int codigo, int idUsuario) { codigo_ = codigo; idUsuario_ = idUsuario; ativa_ = true; }
    /** @brief Desativa a sessao. */
    void encerrar() { ativa_ = false; }
    /** @brief Codigo. */
    int codigo() const { return codigo_; }
    /** @brief Usuario. */
    int idUsuario() const { return idUsuario_; }
    /** @brief Estado. */
    bool ativa() const { return ativa_; }
private:
    int codigo_ = 0;
    int idUsuario_ = 0;
    bool ativa_ = false;
};

/** @brief Body de Oferta: estado e regras de estoque. */
class OfertaBody : public Body {
public:
    /** @brief Define os dados do lote e ativa a oferta. */
    void definir(int id, int idRestaurante, const std::string& descricao, int quantidade,
                 double pesoTotalKg, double precoUnitario, const std::string& janelaRetirada) {
        e_.id = id;
        e_.idRestaurante = idRestaurante;
        e_.descricao = descricao;
        e_.quantidadeTotal = quantidade;
        e_.quantidadeDisponivel = quantidade;
        e_.pesoTotalKg = pesoTotalKg;
        e_.precoUnitario = precoUnitario;
        e_.janelaRetirada = janelaRetirada;
        e_.ativa = true;
    }
    /** @brief Copia o estado de outro body (usado por clonar()). */
    void copiarDe(const OfertaBody& outro) { e_ = outro.e_; }

    /** @brief Verifica identificadores, quantidade, peso, preco, descricao e janela. */
    bool valida() const {
        return e_.id > 0 && e_.idRestaurante > 0 && temTexto(e_.descricao) &&
               e_.quantidadeTotal > 0 && std::isfinite(e_.pesoTotalKg) &&
               e_.pesoTotalKg > 0.0 && std::isfinite(e_.precoUnitario) &&
               e_.precoUnitario > 0.0 && temTexto(e_.janelaRetirada);
    }
    /** @brief Reduz o saldo se a quantidade for valida. */
    bool reservar(int quantidade) {
        if (!valida() || !e_.ativa || quantidade <= 0 || quantidade > e_.quantidadeDisponivel) {
            return false;
        }
        e_.quantidadeDisponivel -= quantidade;
        return true;
    }
    /** @brief Restaura somente unidades que estavam reservadas. */
    bool restaurarDisponibilidade(int quantidade) {
        if (!valida() || e_.quantidadeDisponivel < 0 ||
            e_.quantidadeDisponivel > e_.quantidadeTotal || quantidade <= 0 ||
            quantidade > e_.quantidadeTotal - e_.quantidadeDisponivel) {
            return false;
        }
        e_.quantidadeDisponivel += quantidade;
        return true;
    }
    /** @brief Identificador. */
    int id() const { return e_.id; }
    /** @brief Restaurante. */
    int idRestaurante() const { return e_.idRestaurante; }
    /** @brief Descricao. */
    const std::string& descricao() const { return e_.descricao; }
    /** @brief Quantidade inicial. */
    int quantidadeTotal() const { return e_.quantidadeTotal; }
    /** @brief Saldo. */
    int quantidadeDisponivel() const { return e_.quantidadeDisponivel; }
    /** @brief Peso por unidade. */
    double pesoPorUnidadeKg() const {
        return e_.quantidadeTotal > 0 ? e_.pesoTotalKg / e_.quantidadeTotal : 0.0;
    }
    /** @brief Preco unitario. */
    double precoUnitario() const { return e_.precoUnitario; }
    /** @brief Janela de retirada. */
    const std::string& janelaRetirada() const { return e_.janelaRetirada; }
    /** @brief Marcada como ativa. */
    bool ativa() const { return e_.ativa; }
    /** @brief Ativa e com saldo. */
    bool estaAtiva() const { return e_.ativa && e_.quantidadeDisponivel > 0; }
private:
    /** @brief Estado copiavel (o Body em si nao permite copia). */
    struct Estado {
        int id = 0;
        int idRestaurante = 0;
        std::string descricao;
        int quantidadeTotal = 0;
        int quantidadeDisponivel = 0;
        double pesoTotalKg = 0.0;
        double precoUnitario = 0.0;
        std::string janelaRetirada;
        bool ativa = false;
    } e_;
};

/** @brief Body de Reserva: estado e regras de cancelamento e retirada. */
class ReservaBody : public Body {
public:
    /** @brief Define os dados da reserva pendente. */
    void definir(int id, int idOferta, int idConsumidor, int quantidade) {
        e_.id = id;
        e_.idOferta = idOferta;
        e_.idConsumidor = idConsumidor;
        e_.quantidadeReservada = quantidade;
    }
    /** @brief Copia o estado de outro body (usado por clonar()). */
    void copiarDe(const ReservaBody& outro) { e_ = outro.e_; }

    /** @brief Cancela se estiver pendente. */
    bool cancelar() {
        if (e_.id <= 0 || e_.idOferta <= 0 || e_.idConsumidor <= 0 ||
            e_.quantidadeReservada <= 0 || e_.situacao != EstadoReserva::Pendente) {
            return false;
        }
        e_.situacao = EstadoReserva::Cancelada;
        return true;
    }
    /** @brief Registra a retirada integral. */
    bool confirmarRetirada(int quantidadeRetirada, double pesoAproveitadoKg, double valorRecebido) {
        // Retirada parcial fica fora do escopo ate que sua regra seja definida.
        if (e_.id <= 0 || e_.idOferta <= 0 || e_.idConsumidor <= 0 ||
            e_.situacao != EstadoReserva::Pendente || quantidadeRetirada <= 0 ||
            quantidadeRetirada != e_.quantidadeReservada ||
            !std::isfinite(pesoAproveitadoKg) || pesoAproveitadoKg <= 0.0 ||
            !std::isfinite(valorRecebido) || valorRecebido <= 0.0) {
            return false;
        }
        e_.quantidadeRetirada = quantidadeRetirada;
        e_.pesoAproveitadoKg = pesoAproveitadoKg;
        e_.valorRecebido = valorRecebido;
        e_.situacao = EstadoReserva::Retirada;
        return true;
    }
    /** @brief Identificador. */
    int id() const { return e_.id; }
    /** @brief Oferta. */
    int idOferta() const { return e_.idOferta; }
    /** @brief Titular. */
    int idConsumidor() const { return e_.idConsumidor; }
    /** @brief Quantidade reservada. */
    int quantidadeReservada() const { return e_.quantidadeReservada; }
    /** @brief Quantidade retirada. */
    int quantidadeRetirada() const { return e_.quantidadeRetirada; }
    /** @brief Valor recebido. */
    double valorRecebido() const { return e_.valorRecebido; }
    /** @brief Peso aproveitado. */
    double pesoAproveitadoKg() const { return e_.pesoAproveitadoKg; }
    /** @brief Estado. */
    EstadoReserva situacao() const { return e_.situacao; }
private:
    /** @brief Estado copiavel (o Body em si nao permite copia). */
    struct Estado {
        int id = 0;
        int idOferta = 0;
        int idConsumidor = 0;
        int quantidadeReservada = 0;
        int quantidadeRetirada = 0;
        double valorRecebido = 0.0;
        double pesoAproveitadoKg = 0.0;
        EstadoReserva situacao = EstadoReserva::Pendente;
    } e_;
};

// =========================== Handles ===========================
// Construtores, copia, atribuicao e destrutor ficam aqui (e nao no
// cabecalho) porque so neste arquivo os bodies sao tipos completos.

Restaurante::Restaurante() = default;
Restaurante::Restaurante(int id, const std::string& nome) { pImpl_->definir(id, nome); }
Restaurante::Restaurante(const Restaurante& outro) : Handle<RestauranteBody>(outro) {}
Restaurante& Restaurante::operator=(const Restaurante& outro) {
    Handle<RestauranteBody>::operator=(outro);
    return *this;
}
Restaurante::~Restaurante() = default;
int Restaurante::id() const { return pImpl_->id(); }
const std::string& Restaurante::nome() const { return pImpl_->nome(); }

Usuario::Usuario() = default;
Usuario::Usuario(int id, const std::string& email, const std::string& senha,
                 Perfil perfil, int idRestaurante) {
    pImpl_->definir(id, email, senha, perfil, idRestaurante);
}
Usuario::Usuario(const Usuario& outro) : Handle<UsuarioBody>(outro) {}
Usuario& Usuario::operator=(const Usuario& outro) {
    Handle<UsuarioBody>::operator=(outro);
    return *this;
}
Usuario::~Usuario() = default;
int Usuario::id() const { return pImpl_->id(); }
const std::string& Usuario::email() const { return pImpl_->email(); }
Perfil Usuario::perfil() const { return pImpl_->perfil(); }
int Usuario::idRestaurante() const { return pImpl_->idRestaurante(); }
bool Usuario::conferirSenha(const std::string& senha) const { return pImpl_->conferirSenha(senha); }

Sessao::Sessao() = default;
Sessao::Sessao(int codigo, int idUsuario) { pImpl_->abrir(codigo, idUsuario); }
Sessao::Sessao(const Sessao& outra) : Handle<SessaoBody>(outra) {}
Sessao& Sessao::operator=(const Sessao& outra) {
    Handle<SessaoBody>::operator=(outra);
    return *this;
}
Sessao::~Sessao() = default;
int Sessao::codigo() const { return pImpl_->codigo(); }
int Sessao::idUsuario() const { return pImpl_->idUsuario(); }
void Sessao::encerrar() { pImpl_->encerrar(); }
bool Sessao::ativa() const { return pImpl_->ativa(); }
bool Sessao::autenticada() const { return ativa(); }

Oferta::Oferta() = default;
Oferta::Oferta(int id, int idRestaurante, const std::string& descricao,
               int quantidade, double pesoTotalKg, double precoUnitario,
               const std::string& janelaRetirada) {
    pImpl_->definir(id, idRestaurante, descricao, quantidade, pesoTotalKg,
                    precoUnitario, janelaRetirada);
}
Oferta::Oferta(const Oferta& outra) : Handle<OfertaBody>(outra) {}
Oferta& Oferta::operator=(const Oferta& outra) {
    Handle<OfertaBody>::operator=(outra);
    return *this;
}
Oferta::~Oferta() = default;
Oferta Oferta::clonar() const {
    Oferta copia;
    copia.pImpl_->copiarDe(*pImpl_);
    return copia;
}
bool Oferta::valida() const { return pImpl_->valida(); }
bool Oferta::reservar(int quantidade) { return pImpl_->reservar(quantidade); }
bool Oferta::restaurarDisponibilidade(int quantidade) {
    return pImpl_->restaurarDisponibilidade(quantidade);
}
int Oferta::id() const { return pImpl_->id(); }
int Oferta::idRestaurante() const { return pImpl_->idRestaurante(); }
const std::string& Oferta::descricao() const { return pImpl_->descricao(); }
int Oferta::quantidadeTotal() const { return pImpl_->quantidadeTotal(); }
int Oferta::quantidadeDisponivel() const { return pImpl_->quantidadeDisponivel(); }
double Oferta::pesoPorUnidadeKg() const { return pImpl_->pesoPorUnidadeKg(); }
double Oferta::precoUnitario() const { return pImpl_->precoUnitario(); }
const std::string& Oferta::janelaRetirada() const { return pImpl_->janelaRetirada(); }
bool Oferta::ativa() const { return pImpl_->ativa(); }
bool Oferta::estaAtiva() const { return pImpl_->estaAtiva(); }

Reserva::Reserva() = default;
Reserva::Reserva(int id, int idOferta, int idConsumidor, int quantidade) {
    pImpl_->definir(id, idOferta, idConsumidor, quantidade);
}
Reserva::Reserva(const Reserva& outra) : Handle<ReservaBody>(outra) {}
Reserva& Reserva::operator=(const Reserva& outra) {
    Handle<ReservaBody>::operator=(outra);
    return *this;
}
Reserva::~Reserva() = default;
Reserva Reserva::clonar() const {
    Reserva copia;
    copia.pImpl_->copiarDe(*pImpl_);
    return copia;
}
bool Reserva::cancelar() { return pImpl_->cancelar(); }
bool Reserva::confirmarRetirada(int quantidadeRetirada, double pesoAproveitadoKg,
                                double valorRecebido) {
    return pImpl_->confirmarRetirada(quantidadeRetirada, pesoAproveitadoKg, valorRecebido);
}
int Reserva::id() const { return pImpl_->id(); }
int Reserva::idOferta() const { return pImpl_->idOferta(); }
int Reserva::idConsumidor() const { return pImpl_->idConsumidor(); }
int Reserva::quantidadeReservada() const { return pImpl_->quantidadeReservada(); }
int Reserva::quantidadeRetirada() const { return pImpl_->quantidadeRetirada(); }
double Reserva::valorRecebido() const { return pImpl_->valorRecebido(); }
double Reserva::pesoAproveitadoKg() const { return pImpl_->pesoAproveitadoKg(); }
bool Reserva::retiradaConfirmada() const { return pImpl_->situacao() == EstadoReserva::Retirada; }
EstadoReserva Reserva::situacao() const { return pImpl_->situacao(); }
