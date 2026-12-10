/** @file unit_SistemaComposto.cpp
 * @brief Testes unitarios da classe SistemaComposto (padrao Composite).
 *
 * Arvore usada na maioria dos testes (a mesma da demonstracao):
 *
 *     Rede Minas
 *       Ouro Preto
 *         Ouro Preto - Centro   (gerentes "centro.")
 *         Ouro Preto - Bauxita  (gerentes "bauxita.")
 *       Mariana
 *         Mariana - Centro      (gerentes "mariana.")
 *
 * Os consumidores de demonstracao existem em todos os sistemas locais.
 */
#include <assert.h>
#include <atomic>
#include <cmath>
#include <stdexcept>
#include <thread>
#include <vector>
#include "unit_SistemaComposto.h"
#include "apoio_handle_body.h"
#include "../../src/nucleo/sistema_composto.h"
#include "../../src/nucleo/system.h"

namespace {
const char* SENHA_G = "gerente123";
const char* SENHA_C = "consumidor123";
const char* CONSUMIDOR_1 = "consumidor@savefood.demo";
const char* CONSUMIDOR_2 = "consumidor2@savefood.demo";

bool quase(double a, double b) { return std::fabs(a - b) < 1e-9; }

/** @brief A arvore rede -> cidades -> sistemas locais. */
struct Arvore {
    SistemaComposto rede{"Rede Minas"};
    SistemaComposto ouroPreto{"Ouro Preto"};
    SistemaComposto mariana{"Mariana"};
    SistemaSaveFood centro{"Ouro Preto - Centro", "centro."};
    SistemaSaveFood bauxita{"Ouro Preto - Bauxita", "bauxita."};
    SistemaSaveFood marianaCentro{"Mariana - Centro", "mariana."};
    Arvore() {
        assert(ouroPreto.adicionar(centro));
        assert(ouroPreto.adicionar(bauxita));
        assert(mariana.adicionar(marianaCentro));
        assert(rede.adicionar(ouroPreto));
        assert(rede.adicionar(mariana));
    }
};

/** @brief Publica uma oferta pela raiz com o gerente do sistema local indicado. */
int publicarPelaRaiz(SistemaComposto& raiz, const std::string& prefixo, const std::string& desc,
                     int quantidade = 4) {
    Sessao g = raiz.entrar(prefixo + "gerente@savefood.demo", SENHA_G);
    const int id = raiz.publicarOferta(g, desc, quantidade, 2.0, 10.0, "18h-19h");
    raiz.sair(g);
    return id;
}

/** @brief Implementacao estranha ao nucleo, para testar a recusa de adicionar(). */
class SistemaEstranho : public ISistemaSaveFood {
public:
    Sessao entrar(const std::string&, const std::string&) override { return Sessao(); }
    bool sair(Sessao&) override { return false; }
    int publicarOferta(const Sessao&, const std::string&, int, double, double,
                       const std::string&, Oferta*) override { return 0; }
    std::vector<Oferta> consultarOfertas(const Sessao&, const std::string&) const override { return {}; }
    bool detalhesOferta(const Sessao&, int, Oferta&) const override { return false; }
    bool reservar(const Sessao&, int, int, int&, Reserva*) override { return false; }
    bool cancelarReserva(const Sessao&, int) override { return false; }
    std::vector<Reserva> minhasReservas(const Sessao&) const override { return {}; }
    bool permitir(const Sessao&, Perfil, int) const override { return false; }
    std::vector<Reserva> listarReservas(const Sessao&) const override { return {}; }
    bool confirmarRetirada(const Sessao&, int, int, double, double) override { return false; }
    ResumoIndicadores obterResumo(const Sessao&) const override { return ResumoIndicadores(); }
    int saldoOferta(const Sessao&, int) const override { return -1; }
    std::string nome() const override { return "estranho"; }
};
}

void unit_SistemaComposto_constructor(void) {
    SistemaComposto padrao;
    assert(padrao.nome() == "Sistema composto");
    assert(padrao.numeroDeFilhos() == 0);
    assert(!padrao.entrar(CONSUMIDOR_1, SENHA_C).ativa());   // composto vazio nao autentica

    SistemaComposto rede("Rede Minas");
    assert(rede.nome() == "Rede Minas" && rede.numeroDeFilhos() == 0);
}

void unit_SistemaComposto_copyConstructor(void) {
    verificarCopiaCompartilhaBody<SistemaComposto>(
        [] {
            SistemaComposto c("Ouro Preto");
            c.adicionar(SistemaSaveFood("Centro"));
            return c;
        },
        [](const SistemaComposto& a, const SistemaComposto& b) {
            return a.numeroDeFilhos() == 1 && &a.filho(0) == &b.filho(0);
        });
    // A copia e o mesmo composto: um filho adicionado por ela aparece no original.
    SistemaComposto original("Rede");
    SistemaComposto copia(original);
    assert(copia.adicionar(SistemaSaveFood("Local")));
    assert(original.numeroDeFilhos() == 1);
}

void unit_SistemaComposto_assignmentOperator(void) {
    // s3 = s4: a arvore inteira de s3 (composto + folha + dados) e liberada.
    verificarAtribuicaoCompartilhaBody<SistemaComposto>(
        [] {
            SistemaComposto c("tiago");
            c.adicionar(SistemaSaveFood("folha de tiago"));
            return c;
        },
        [] {
            SistemaComposto c("antonio");
            c.adicionar(SistemaSaveFood("folha de antonio"));
            return c;
        },
        [](const SistemaComposto& a, const SistemaComposto& b) {
            return a.nome() == "antonio" && &a.filho(0) == &b.filho(0);
        });
}

void unit_SistemaComposto_destructor(void) {
    verificarDestrutorLiberaBody<SistemaComposto>([] {
        SistemaComposto rede("Rede");
        SistemaComposto cidade("Cidade");
        cidade.adicionar(SistemaSaveFood("Local"));
        rede.adicionar(cidade);
        return rede;
    });
    // Ao destruir o pai, o filho fica livre para ser adotado por outro composto.
    SistemaSaveFood local("Local");
    {
        SistemaComposto pai("Pai");
        assert(pai.adicionar(local));
        SistemaComposto outro("Outro");
        assert(!outro.adicionar(local));   // ainda tem pai
    }
    SistemaComposto novoPai("Novo pai");
    assert(novoPai.adicionar(local));
}

void unit_SistemaComposto_adicionar(void) {
    SistemaComposto a("A"), b("B"), c("C");
    SistemaSaveFood folha("folha");
    assert(a.adicionar(folha));
    assert(a.numeroDeFilhos() == 1);
    assert(!a.adicionar(folha));          // ja e filho
    assert(!b.adicionar(folha));          // um sistema so tem um pai
    assert(!a.adicionar(a));              // o composto nao contem a si mesmo
    SistemaComposto copiaDeA(a);
    assert(!a.adicionar(copiaDeA));       // uma copia do handle e o mesmo composto

    // Ciclos: A -> B -> C; C nao pode conter A nem B.
    assert(a.adicionar(b));
    assert(b.adicionar(c));
    assert(!c.adicionar(a));
    assert(!c.adicionar(b));
    assert(!b.adicionar(a));

    SistemaEstranho estranho;
    assert(!a.adicionar(estranho));       // implementacao desconhecida
    assert(a.numeroDeFilhos() == 2);
}

void unit_SistemaComposto_remover(void) {
    Arvore t;
    const int idPao = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo");
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    assert(t.rede.consultarOfertas(c).size() == 1);

    assert(t.rede.remover(t.mariana));
    assert(t.rede.numeroDeFilhos() == 1);
    assert(t.rede.consultarOfertas(c).empty());      // Mariana saiu da rede
    assert(t.rede.saldoOferta(c, idPao) == -1);      // o ID traduzido deixou de valer
    assert(!t.rede.remover(t.mariana));              // nao e mais filho
    assert(!t.rede.remover(t.centro));               // neto, nao filho direto

    SistemaComposto outraRede("Outra rede");
    assert(outraRede.adicionar(t.mariana));          // livre para outro pai
    SistemaEstranho estranho;
    assert(!t.rede.remover(estranho));
}

void unit_SistemaComposto_numeroDeFilhos(void) {
    Arvore t;
    assert(t.rede.numeroDeFilhos() == 2);
    assert(t.ouroPreto.numeroDeFilhos() == 2);
    assert(t.mariana.numeroDeFilhos() == 1);
    SistemaComposto vazio("Vazio");
    assert(vazio.numeroDeFilhos() == 0);
}

void unit_SistemaComposto_filho(void) {
    Arvore t;
    assert(t.rede.filho(0).nome() == "Ouro Preto");   // ordem de inclusao
    assert(t.rede.filho(1).nome() == "Mariana");
    // Navegacao recursiva: filho de filho.
    const auto& cidade = dynamic_cast<const ISistemaComposto&>(t.rede.filho(0));
    assert(cidade.filho(1).nome() == "Ouro Preto - Bauxita");
    bool lancou = false;
    try {
        t.rede.filho(2);
    } catch (const std::out_of_range&) {
        lancou = true;
    }
    assert(lancou);
}

void unit_SistemaComposto_entrar(void) {
    Arvore t;
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    assert(c.ativa());
    assert(t.rede.permitir(c, Perfil::Consumidor));
    Sessao g = t.rede.entrar("centro.gerente@savefood.demo", SENHA_G);
    assert(g.ativa() && t.rede.permitir(g, Perfil::Gerente));
    assert(!t.rede.entrar(CONSUMIDOR_1, "errada").ativa());
    assert(!t.rede.entrar("ninguem@savefood.demo", SENHA_C).ativa());
    assert(!t.rede.entrar("", SENHA_C).ativa());
    // Uma sessao da rede nao vale num sistema local, e vice-versa.
    assert(!t.centro.permitir(c, Perfil::Consumidor));
    Sessao local = t.centro.entrar(CONSUMIDOR_1, SENHA_C);
    assert(!t.rede.permitir(local, Perfil::Consumidor));
}

void unit_SistemaComposto_sair(void) {
    Arvore t;
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    Sessao copia = c;
    assert(t.rede.sair(c));
    assert(!c.ativa() && !copia.ativa());                // copias compartilham o body
    assert(!t.rede.permitir(copia, Perfil::Consumidor));
    assert(!t.rede.sair(c));
    Sessao vazia;
    assert(!t.rede.sair(vazia));
}

void unit_SistemaComposto_publicarOferta(void) {
    Arvore t;
    Sessao gCentro = t.rede.entrar("centro.gerente@savefood.demo", SENHA_G);
    Sessao gMariana = t.rede.entrar("mariana.gerente@savefood.demo", SENHA_G);
    Oferta publicada;
    const int id1 = t.rede.publicarOferta(gCentro, "Marmita", 5, 2.5, 12.0, "18h-19h", &publicada);
    const int id2 = t.rede.publicarOferta(gMariana, "Pao", 10, 1.0, 3.0, "8h-9h");
    assert(id1 > 0 && id2 > 0 && id1 != id2);       // os dois IDs locais sao 1; os da rede diferem
    assert(publicada.id() == id1 && publicada.descricao() == "Marmita");
    assert(publicada.quantidadeDisponivel() == 5);

    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    assert(t.rede.publicarOferta(c, "X", 1, 1.0, 1.0, "8h") == 0);          // consumidor
    assert(t.rede.publicarOferta(gCentro, "", 1, 1.0, 1.0, "8h") == 0);     // dados invalidos
    assert(t.rede.publicarOferta(Sessao(), "X", 1, 1.0, 1.0, "8h") == 0);

    // Gerente reconhecido em dois filhos: destino ambiguo, publicacao recusada.
    SistemaComposto cidade("Cidade");
    cidade.adicionar(SistemaSaveFood("Loja 1"));
    cidade.adicionar(SistemaSaveFood("Loja 2"));
    Sessao gAmbos = cidade.entrar("gerente@savefood.demo", SENHA_G);
    assert(gAmbos.ativa());
    assert(cidade.publicarOferta(gAmbos, "X", 1, 1.0, 1.0, "8h") == 0);
}

void unit_SistemaComposto_consultarOfertas(void) {
    Arvore t;
    publicarPelaRaiz(t.rede, "centro.", "Marmita");
    publicarPelaRaiz(t.rede, "bauxita.", "Sopa");
    publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo");

    Sessao naRede = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    Sessao emOuroPreto = t.ouroPreto.entrar(CONSUMIDOR_1, SENHA_C);
    assert(t.rede.consultarOfertas(naRede).size() == 3);           // a rede inteira
    assert(t.ouroPreto.consultarOfertas(emOuroPreto).size() == 2); // so a subarvore
    assert(t.rede.consultarOfertas(naRede, "PAO").size() == 1);    // pesquisa repassada
    assert(t.rede.consultarOfertas(Sessao()).empty());

    // Profundidade arbitraria: uma cadeia de 6 compostos ate a folha.
    SistemaSaveFood folha("Folha", "f.");
    std::vector<SistemaComposto> niveis;
    for (int i = 0; i < 6; ++i) {
        niveis.emplace_back("Nivel " + std::to_string(i));
    }
    assert(niveis[5].adicionar(folha));
    for (int i = 4; i >= 0; --i) {
        assert(niveis[i].adicionar(niveis[i + 1]));
    }
    assert(publicarPelaRaiz(niveis[0], "f.", "Lote profundo") > 0);
    Sessao c = niveis[0].entrar(CONSUMIDOR_1, SENHA_C);
    auto achadas = niveis[0].consultarOfertas(c);
    assert(achadas.size() == 1 && achadas.front().descricao() == "Lote profundo");
}

void unit_SistemaComposto_detalhesOferta(void) {
    Arvore t;
    const int id = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo");
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    Oferta vista;
    assert(t.rede.detalhesOferta(c, id, vista));
    assert(vista.id() == id && vista.descricao() == "Pao de queijo");
    assert(!t.rede.detalhesOferta(c, 999, vista));
    // Gerente do Centro nao tem sessao em Mariana: nao alcanca a oferta.
    Sessao gCentro = t.rede.entrar("centro.gerente@savefood.demo", SENHA_G);
    assert(!t.rede.detalhesOferta(gCentro, id, vista));
}

void unit_SistemaComposto_reservar(void) {
    Arvore t;
    const int idPao = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo", 4);
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    int idReserva = 0;
    Reserva criada;
    assert(t.rede.reservar(c, idPao, 3, idReserva, &criada));
    assert(idReserva > 0 && criada.id() == idReserva && criada.idOferta() == idPao);
    assert(t.rede.saldoOferta(c, idPao) == 1);
    // O sistema local registrou a reserva (visto pelo proprio sistema local).
    Sessao cLocal = t.marianaCentro.entrar(CONSUMIDOR_1, SENHA_C);
    assert(t.marianaCentro.minhasReservas(cLocal).size() == 1);
    int recusada = -5;
    assert(!t.rede.reservar(c, idPao, 2, recusada));   // acima do saldo
    assert(!t.rede.reservar(c, 999, 1, recusada));
    assert(recusada == -5);

    // Secao 3.3 atraves da arvore: dois consumidores disputam 3 de 4 unidades.
    for (int rodada = 0; rodada < 50; ++rodada) {
        Arvore a;
        const int disputada = publicarPelaRaiz(a.rede, "bauxita.", "Disputada", 4);
        Sessao c1 = a.rede.entrar(CONSUMIDOR_1, SENHA_C);
        Sessao c2 = a.rede.entrar(CONSUMIDOR_2, SENHA_C);
        std::atomic<bool> largada(false);
        bool ok1 = false, ok2 = false;
        int id1 = 0, id2 = 0;
        std::thread t1([&] { while (!largada) {} ok1 = a.rede.reservar(c1, disputada, 3, id1); });
        std::thread t2([&] { while (!largada) {} ok2 = a.rede.reservar(c2, disputada, 3, id2); });
        largada = true;
        t1.join();
        t2.join();
        assert(ok1 != ok2);
        assert(a.rede.saldoOferta(c1, disputada) == 1);
    }
}

void unit_SistemaComposto_cancelarReserva(void) {
    Arvore t;
    const int idPao = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo", 4);
    Sessao c1 = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    Sessao c2 = t.rede.entrar(CONSUMIDOR_2, SENHA_C);
    int id = 0;
    assert(t.rede.reservar(c1, idPao, 2, id));
    assert(!t.rede.cancelarReserva(c2, id));        // nao e o titular
    assert(t.rede.cancelarReserva(c1, id));
    assert(t.rede.saldoOferta(c1, idPao) == 4);     // saldo restaurado no sistema local
    assert(!t.rede.cancelarReserva(c1, id));        // uma unica vez
    assert(!t.rede.cancelarReserva(c1, 999));
}

void unit_SistemaComposto_minhasReservas(void) {
    Arvore t;
    const int idMarmita = publicarPelaRaiz(t.rede, "centro.", "Marmita");
    const int idPao = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo");
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    int r1 = 0, r2 = 0;
    assert(t.rede.reservar(c, idMarmita, 1, r1));
    assert(t.rede.reservar(c, idPao, 2, r2));
    auto minhas = t.rede.minhasReservas(c);
    assert(minhas.size() == 2);                     // reunidas de dois sistemas locais
    assert(minhas[0].id() != minhas[1].id());       // IDs da rede, sem colisao
    bool achouPao = false;
    for (const Reserva& r : minhas) {
        if (r.id() == r2) {
            achouPao = r.idOferta() == idPao && r.quantidadeReservada() == 2;
        }
    }
    assert(achouPao);
    assert(t.rede.minhasReservas(Sessao()).empty());
}

void unit_SistemaComposto_permitir(void) {
    Arvore t;
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    Sessao g = t.rede.entrar("bauxita.gerente@savefood.demo", SENHA_G);
    assert(t.rede.permitir(c, Perfil::Consumidor));
    assert(!t.rede.permitir(c, Perfil::Gerente));
    assert(t.rede.permitir(g, Perfil::Gerente));
    assert(t.rede.permitir(g, Perfil::Gerente, 1));
    assert(!t.rede.permitir(Sessao(), Perfil::Consumidor));
}

void unit_SistemaComposto_listarReservas(void) {
    Arvore t;
    const int idMarmita = publicarPelaRaiz(t.rede, "centro.", "Marmita");
    const int idPao = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo");
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    int r1 = 0, r2 = 0;
    assert(t.rede.reservar(c, idMarmita, 1, r1));
    assert(t.rede.reservar(c, idPao, 1, r2));
    Sessao gCentro = t.rede.entrar("centro.gerente@savefood.demo", SENHA_G);
    Sessao gMariana = t.rede.entrar("mariana.gerente@savefood.demo", SENHA_G);
    auto doCentro = t.rede.listarReservas(gCentro);
    auto deMariana = t.rede.listarReservas(gMariana);
    assert(doCentro.size() == 1 && doCentro.front().id() == r1);
    assert(deMariana.size() == 1 && deMariana.front().id() == r2);
    assert(t.rede.listarReservas(c).empty());
}

void unit_SistemaComposto_confirmarRetirada(void) {
    Arvore t;
    const int idPao = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo");
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    int id = 0;
    assert(t.rede.reservar(c, idPao, 2, id));
    Sessao gCentro = t.rede.entrar("centro.gerente@savefood.demo", SENHA_G);
    Sessao gMariana = t.rede.entrar("mariana.gerente@savefood.demo", SENHA_G);
    assert(!t.rede.confirmarRetirada(gCentro, id, 2, 1.0, 20.0));   // outro sistema local
    assert(!t.rede.confirmarRetirada(gMariana, id, 1, 0.5, 10.0));  // parcial
    assert(t.rede.confirmarRetirada(gMariana, id, 2, 1.0, 20.0));
    assert(!t.rede.confirmarRetirada(gMariana, id, 2, 1.0, 20.0));  // duplicada
    assert(t.rede.minhasReservas(c).front().situacao() == EstadoReserva::Retirada);
}

void unit_SistemaComposto_obterResumo(void) {
    // Rede em que o mesmo gerente atende as tres lojas (contas sem prefixo):
    // o resumo pela raiz soma, recursivamente, todos os niveis.
    SistemaComposto rede("Rede"), cidade("Cidade");
    SistemaSaveFood loja1("Loja 1"), loja2("Loja 2"), loja3("Loja 3");
    assert(cidade.adicionar(loja1) && cidade.adicionar(loja2));
    assert(rede.adicionar(cidade) && rede.adicionar(loja3));
    SistemaSaveFood* lojas[] = {&loja1, &loja2, &loja3};
    const double valores[] = {24.0, 12.0, 6.0};
    for (int i = 0; i < 3; ++i) {
        Sessao g = lojas[i]->entrar("gerente@savefood.demo", SENHA_G);
        Sessao c = lojas[i]->entrar(CONSUMIDOR_1, SENHA_C);
        const int oferta = lojas[i]->publicarOferta(g, "Lote", 2, 1.0, valores[i] / 2, "18h");
        int id = 0;
        assert(lojas[i]->reservar(c, oferta, 2, id));
        assert(lojas[i]->confirmarRetirada(g, id, 2, 1.0, valores[i]));
    }
    Sessao gRede = rede.entrar("gerente@savefood.demo", SENHA_G);
    ResumoIndicadores total = rede.obterResumo(gRede);
    assert(quase(total.receitaBrutaReais, 42.0) && quase(total.pesoAproveitadoKg, 3.0));
    Sessao gCidade = cidade.entrar("gerente@savefood.demo", SENHA_G);
    assert(quase(cidade.obterResumo(gCidade).receitaBrutaReais, 36.0));  // so a subarvore
    Sessao c = rede.entrar(CONSUMIDOR_1, SENHA_C);
    assert(quase(rede.obterResumo(c).receitaBrutaReais, 0.0));           // consumidor
}

void unit_SistemaComposto_saldoOferta(void) {
    Arvore t;
    const int idPao = publicarPelaRaiz(t.rede, "mariana.", "Pao de queijo", 7);
    Sessao c = t.rede.entrar(CONSUMIDOR_1, SENHA_C);
    Sessao gCentro = t.rede.entrar("centro.gerente@savefood.demo", SENHA_G);
    assert(t.rede.saldoOferta(c, idPao) == 7);
    assert(t.rede.saldoOferta(gCentro, idPao) == -1);   // sem sessao em Mariana
    assert(t.rede.saldoOferta(c, 999) == -1);
    assert(t.rede.saldoOferta(Sessao(), idPao) == -1);
}

void unit_SistemaComposto_nome(void) {
    Arvore t;
    assert(t.rede.nome() == "Rede Minas");
    assert(t.ouroPreto.nome() == "Ouro Preto");
    assert(t.rede.filho(1).nome() == "Mariana");
}

void run_unit_test_SistemaComposto(void) {
    unit_SistemaComposto_constructor();
    unit_SistemaComposto_copyConstructor();
    unit_SistemaComposto_assignmentOperator();
    unit_SistemaComposto_destructor();
    unit_SistemaComposto_adicionar();
    unit_SistemaComposto_remover();
    unit_SistemaComposto_numeroDeFilhos();
    unit_SistemaComposto_filho();
    unit_SistemaComposto_entrar();
    unit_SistemaComposto_sair();
    unit_SistemaComposto_publicarOferta();
    unit_SistemaComposto_consultarOfertas();
    unit_SistemaComposto_detalhesOferta();
    unit_SistemaComposto_reservar();
    unit_SistemaComposto_cancelarReserva();
    unit_SistemaComposto_minhasReservas();
    unit_SistemaComposto_permitir();
    unit_SistemaComposto_listarReservas();
    unit_SistemaComposto_confirmarRetirada();
    unit_SistemaComposto_obterResumo();
    unit_SistemaComposto_saldoOferta();
    unit_SistemaComposto_nome();
}
