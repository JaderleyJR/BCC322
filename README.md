# SaveFood

Projeto em C++17 para a disciplina de Engenharia de Software da UFOP.
O codigo implementa o fluxo comercial minimo definido no backlog: acesso,
publicacao, consulta, reserva, cancelamento, confirmacao presencial e
indicadores basicos (SB01 a SB06 do Projeto da API).

**Composite.** Sistemas podem ser feitos de sistemas (rede -> cidades ->
sistemas locais); veja a secao "Padrao Composite".

**Handle/Body (Bridge).** Todas as classes concretas aplicam o template
Handle/Body do professor; veja a secao "Idioma Handle/Body".

**Sprint 7 - Arquitetura em camadas: componentizacao + fabricas.** Cada camada
do produto e um componente separado (biblioteca compartilhada: `.so` no Linux,
`.dll` no Windows). As camadas superiores conhecem as inferiores apenas por
interfaces abstratas e obtem os objetos por fabricas.

## Arquitetura em camadas

![Camadas](doc/graficos/camadas.svg)

| Camada | Pasta | Componente | Interface publica | Fabrica |
| --- | --- | --- | --- | --- |
| 4 Apresentacao | `src/main.cpp`, `src/apresentacao/` | `bin/savefood` (executavel) | - | - |
| 3 Servicos | `src/servicos/` | `libsavefood_servicos.so` / `savefood_servicos.dll` | `servicos_api.h`: `IServicoAutenticacao`, `IServicoAcesso`, `IServicoOfertas`, `IServicoReservas`, `IServicoRetiradas`, `IServicoIndicadores` | `FabricaServicos` |
| 2 Nucleo | `src/nucleo/` | `libsavefood_nucleo.so` / `savefood_nucleo.dll` | `sistema_api.h`: `ISistemaSaveFood` | `FabricaSistema` |
| 1 Dominio | `src/dominio/` | `libsavefood_dominio.so` / `savefood_dominio.dll` | `model.h`: `Restaurante`, `Usuario`, `Sessao`, `Oferta`, `Reserva`, `ResumoIndicadores` | - |

Regras seguidas:

- **Dependencia so para baixo.** Cada camada inclui apenas cabecalhos da
  camada imediatamente inferior (ou do dominio). Nenhuma camada inclui algo
  de uma camada superior.
- **Dependencia por abstracao.** A apresentacao inclui somente
  `servicos_api.h` (que traz `sistema_api.h`); ela nunca ve `SistemaSaveFood`
  nem `ServicoOfertas`. Os servicos guardam um `ISistemaSaveFood*`, nao a
  classe concreta: por isso `libsavefood_servicos.so` nem precisa do nucleo
  para ser carregada (`readelf -d` lista apenas o dominio).
- **Fabricas como unico ponto de criacao.** `FabricaSistema::criarSistema()`
  e `FabricaServicos::criar...()` devolvem `std::unique_ptr` para a
  interface. Trocar o sistema em memoria por uma versao com banco de dados
  exigira alterar so a fabrica do nucleo; a apresentacao e os servicos nao
  mudam. As fabricas tem construtor removido (`= delete`), pois so possuem
  metodos estaticos.
- **Visibilidade controlada.** As bibliotecas sao compiladas com
  `-fvisibility=hidden` (Linux) e `__declspec(dllexport)` (Windows), via
  `src/exportacao.h`. So as classes marcadas com `SAVEFOOD_<CAMADA>_API` sao
  exportadas; funcoes internas, como `paraMinusculas` e o hash de senha,
  ficam invisiveis fora do componente (`make simbolos` lista o que cada um exporta).
- **Interfaces com destrutor virtual.** Os destrutores das interfaces sao
  definidos nas fabricas (`fabrica_*.cpp`), ancorando a tabela virtual e as
  informacoes de tipo dentro do proprio componente.
- As classes concretas continuam exportadas apenas para os **testes unitarios
  de caixa-branca**. Os **testes funcionais sao de caixa-preta**: usam somente
  fabricas e interfaces, como a apresentacao.

## Padrao Composite: sistemas feitos de sistemas

![Composite](doc/graficos/composite.svg)

Um sistema do SaveFood pode ser formado por outros sistemas, que por sua
vez sao formados por outros, em qualquer profundidade. A arvore adotada e
**rede -> cidades -> sistemas locais de restaurantes**:

```text
Rede Minas [composto, 2 filhos]
  Ouro Preto [composto, 2 filhos]
    Ouro Preto - Centro [sistema local]
    Ouro Preto - Bauxita [sistema local]
  Mariana [composto, 1 filho]
    Mariana - Centro [sistema local]
```

| Papel no padrao | Classe |
| --- | --- |
| Componente | `ISistemaSaveFood` (interface comum a folhas e compostos) |
| Folha | `SistemaSaveFood` (guarda restaurantes, ofertas e reservas de verdade) |
| Composto | `SistemaComposto`, que implementa `ISistemaComposto` e guarda filhos `ISistemaSaveFood` |

**Variante segura.** `adicionar`, `remover`, `numeroDeFilhos` e `filho`
existem somente em `ISistemaComposto`, e nao em `ISistemaSaveFood`: uma
folha nao precisa ter metodos de filhos que nao fariam sentido para ela. O
custo e que, para percorrer a arvore, o cliente pergunta se o componente e
composto (`dynamic_cast`), como faz `descreverArvore()`.

Como o composto tambem e um `ISistemaSaveFood`, a raiz da arvore e usada
exatamente como um sistema simples: a mesma `FabricaServicos`, os mesmos
servicos e as mesmas telas funcionam sobre uma folha, uma cidade ou a rede.

- **Consultas agregam** o resultado de todos os filhos: `consultarOfertas`
  junta os catalogos, `minhasReservas` e `listarReservas` juntam as reservas
  e `obterResumo` soma os indicadores, recursivamente.
- **Operacoes sobre um objeto sao encaminhadas** ao filho que o possui:
  `detalhesOferta`, `reservar`, `cancelarReserva`, `confirmarRetirada` e
  `saldoOferta`. `publicarOferta` vai para o unico filho em que a sessao e
  de gerente (se houver mais de um, o destino e ambiguo e a publicacao e
  recusada: publique no sistema local).
- **Traducao de IDs por nivel.** Cada sistema local numera as proprias
  ofertas a partir de 1. O composto atribui IDs proprios e guarda a
  correspondencia com o par (filho, ID no filho); como cada nivel traduz so
  o seu pedaco, a traducao funciona em qualquer profundidade (os testes
  usam uma cadeia de 6 niveis).
- **Sessoes.** Ao entrar pelo composto, o usuario e autenticado em todos os
  filhos que o reconhecem, e a sessao devolvida vale para todos eles.
  Os codigos de sessao sao unicos no processo inteiro, entao uma sessao de
  um sistema nunca e aceita por engano em outro.
- **Contas de demonstracao.** Cada sistema local tem os proprios gerentes
  (`FabricaSistema::criarSistema("Mariana - Centro", "mariana.")` cria
  `mariana.gerente@savefood.demo`); os consumidores sao clientes da rede e
  existem em todos os sistemas locais.
- **Arvore valida.** `adicionar` recusa: o proprio composto, um ciclo (o
  novo filho ja contem o composto em algum nivel), um sistema que ja tem pai
  (um sistema contado duas vezes distorceria os totais) e implementacoes
  desconhecidas. Com Handle/Body isso tambem evita vazamento: um ciclo
  impediria a contagem de referencias de chegar a zero.
- **Handle/Body.** `SistemaComposto` segue o mesmo idioma das demais classes
  (body em `sistema_composto.cpp`). Os filhos sao guardados como handles que
  compartilham o body do sistema adicionado; destruir a raiz libera a arvore
  inteira, o que os contadores de handles e bodies confirmam.
- **Concorrencia.** Cada composto tem seu mutex e chama os filhos com ele
  travado; as travas sao sempre obtidas de cima para baixo numa arvore sem
  ciclos, entao nao ha espera circular. A disputa da secao 3.3 e repetida
  atraves da arvore nos testes.

## Idioma Handle/Body (Bridge)

![Handle/Body](doc/graficos/handle_body.svg)

Todas as classes concretas usam o template do professor
(`src/dominio/handleBody.h`): a classe publica e o **handle**, que herda de
`Handle<XBody>` e apenas delega (`pImpl_->metodo(...)`); o estado e a logica
ficam no **body** (`XBody`, derivado de `Body`), declarado somente no `.cpp`
do componente. Assim a implementacao fica de fato escondida atras do handle.

| Classe (handle) | Body (escondido em) | Componente |
| --- | --- | --- |
| `Restaurante`, `Usuario`, `Sessao`, `Oferta`, `Reserva` | `model.cpp` | dominio |
| `SistemaSaveFood` | `system.cpp` (`SistemaSaveFoodBody`, com o mutex) | nucleo |
| `ServicoAutenticacao`, `ServicoAcesso`, `ServicoOfertas`, `ServicoReservas`, `ServicoRetiradas`, `ServicoIndicadores` | `services.cpp` | servicos |

**Faz sentido aplicar as interfaces? Nao.** O template e aplicado *ao lado*
da interface, nao *na* interface: o handle implementa a interface e herda de
`Handle<Body>`, exatamente como `SystemHandle : public System` no exemplo do
professor. A interface nao tem estado nem implementacao para esconder ou
compartilhar, e `Handle<T>` faz `new T`, impossivel com classe abstrata.
Por isso `ISistemaSaveFood` e as `IServico*` continuam abstratas. Tambem nao
usam o template as fabricas (so metodos estaticos, sem estado) e as structs
de dados (`ResumoIndicadores`, `DadosOferta`, `FiltroOferta`, `DadosRetirada`),
que nao tem comportamento a esconder.

Aplicacao a interface `System` do professor, equivalente ao `SistemaImpl.h`:

```cpp
class SystemBody : public Body { /* id_, value_, getValue(), getName(), setValue(), setName() */ };

class SystemHandle : public System, public Handle<SystemBody> {
public:
    SystemHandle(std::string id, double v) { pImpl_->setName(id); pImpl_->setValue(v); }
    double getValue() override      { return pImpl_->getValue(); }
    std::string getName() override  { return pImpl_->getName(); }
};
```

Consequencias tratadas no projeto:

- **Copia compartilha.** Copiar ou atribuir um handle nao copia dados: os dois
  passam a usar o mesmo body (contagem de referencias), como no `s3 = s4`
  do `main.cpp` do professor. Encerrar uma copia de `Sessao` encerra todas.
- **`clonar()`.** `Oferta` e `Reserva` ganharam `clonar()`, que cria um body
  novo com os mesmos dados, para quando uma copia independente e necessaria.
- **O sistema nunca entrega handles internos.** `consultarOfertas`,
  `detalhesOferta`, `minhasReservas`, `listarReservas` e as saidas de
  `publicarOferta`/`reservar` devolvem clones. Sem isso, quem recebesse uma
  oferta poderia chamar `reservar()` nela e mudar o estoque sem a trava nem
  as validacoes; os testes de `SistemaSaveFood` verificam essa protecao.
- **Construtores com parametros.** O template so tem `Handle()` (faz `new T`
  sem argumentos); os handles preenchem o body depois, via `pImpl_`, sem
  alterar o template.
- **Contadores de depuracao.** Como no `SistemaImpl.h`, o template conta
  handles e bodies criados e destruidos (`ContadorHandleBody`, no
  componente de dominio, para que DLLs e executaveis compartilhem os mesmos
  contadores). `bin/savefood` e `bin/testes_unitarios` terminam com o
  relatorio `Created/Deleted handles/bodies`, que precisa fechar igual.
- **Ajuste de sintaxe.** No template, `Handle<T>()` virou `Handle()` (e o
  mesmo para copia e destrutor), unica mudanca no codigo do professor: a
  forma original nao compila em C++20. O comportamento nao mudou.
- **Threads.** A contagem de referencias do template nao e atomica. No
  SaveFood os bodies internos so sao tocados com o mutex do sistema e os
  objetos entregues sao clones, entao handles nao sao compartilhados entre
  threads; o ThreadSanitizer nao acusa nada no teste concorrente.

## Arvore de diretorios

O repositorio recebe o nome do produto. O codigo do produto fica em `src`,
os executaveis em `bin` e os testes em `test`. Ha tres arquivos `main.cpp`:
um para o produto, um para os testes funcionais e um para os testes unitarios.

```text
SaveFood/
|-- bin/                          # Componentes (.so/.dll) e executaveis gerados
|-- src/                          # Produto
|   |-- main.cpp                  # Camada 4 - ponto de entrada
|   |-- exportacao.h              # Macros de exportacao dos componentes
|   |-- apresentacao/             # Camada 4 - flow.h / flow.cpp (executarDemonstracao)
|   |-- servicos/                 # Camada 3 - componente savefood_servicos
|   |   |-- servicos_api.h        #   interfaces IServico*, tipos de entrada, FabricaServicos
|   |   |-- services.h / .cpp     #   implementacoes Servico*
|   |   `-- fabrica_servicos.cpp
|   |-- nucleo/                   # Camada 2 - componente savefood_nucleo
|   |   |-- sistema_api.h         #   interfaces ISistemaSaveFood e ISistemaComposto, FabricaSistema
|   |   |-- system.h / .cpp       #   SistemaSaveFood (folha do Composite)
|   |   |-- sistema_composto.h / .cpp  # SistemaComposto (composto do Composite)
|   |   |-- codigo_sessao.h       #   gerador interno de codigos de sessao unicos
|   |   `-- fabrica_sistema.cpp
|   `-- dominio/                  # Camada 1 - componente savefood_dominio
|       |-- handleBody.h          #   template Handle/Body do professor
|       |-- contadorHandleBody.h / .cpp  # contadores de depuracao do template
|       `-- model.h / model.cpp   #   handles do dominio (bodies so no .cpp)
|-- test/
|   |-- unit/
|   |   |-- main.cpp                                      # termina com o relatorio de handles/bodies
|   |   |-- apoio_handle_body.h                           # roteiro s3 = s4 / s3 = s3 reutilizavel
|   |   |-- unit_tests.h / unit_tests.cpp                 # funcoes globais
|   |   |-- unit_Handle.h / unit_Handle.cpp               # template Handle (exemplo tiago/antonio)
|   |   |-- unit_Body.h / unit_Body.cpp                   # template Body
|   |   |-- unit_ContadorHandleBody.h / unit_ContadorHandleBody.cpp
|   |   |-- unit_Restaurante.h / unit_Restaurante.cpp
|   |   |-- unit_Usuario.h / unit_Usuario.cpp
|   |   |-- unit_Sessao.h / unit_Sessao.cpp
|   |   |-- unit_Oferta.h / unit_Oferta.cpp
|   |   |-- unit_Reserva.h / unit_Reserva.cpp
|   |   |-- unit_ResumoIndicadores.h / unit_ResumoIndicadores.cpp
|   |   |-- unit_SistemaSaveFood.h / unit_SistemaSaveFood.cpp
|   |   |-- unit_SistemaComposto.h / unit_SistemaComposto.cpp
|   |   |-- unit_ServicoAutenticacao.h / unit_ServicoAutenticacao.cpp
|   |   |-- unit_ServicoAcesso.h / unit_ServicoAcesso.cpp
|   |   |-- unit_ServicoOfertas.h / unit_ServicoOfertas.cpp
|   |   |-- unit_ServicoReservas.h / unit_ServicoReservas.cpp
|   |   |-- unit_ServicoRetiradas.h / unit_ServicoRetiradas.cpp
|   |   |-- unit_ServicoIndicadores.h / unit_ServicoIndicadores.cpp
|   |   |-- unit_FabricaSistema.h / unit_FabricaSistema.cpp
|   |   `-- unit_FabricaServicos.h / unit_FabricaServicos.cpp
|   `-- funcional/
|       |-- main.cpp
|       |-- funcional_tests.h
|       `-- funcional_tests.cpp
|-- doc/
|   |-- graficos/                 # Diagramas SVG e fontes DOT
|   `-- html/                     # Gerado pelo Doxygen (make docs)
|-- Doxyfile
|-- Makefile
|-- compilar_windows.bat
|-- gerar_documentacao.bat
`-- README.md
```

Os testes incluem o produto por caminho relativo, por exemplo
`#include "../../src/nucleo/system.h"`, por isso a compilacao nao precisa de `-I`.

## Testes unitarios

Convencoes adotadas:

- Para cada classe do produto ha um par `unit_<Classe>.h` / `unit_<Classe>.cpp`.
- Cada metodo publico tem uma funcao de teste independente
  `void unit_<Classe>_<metodo>(void)`. As operacoes canonicas usam os nomes
  `constructor`, `copyConstructor`, `assignmentOperator` e `destructor`.
- Cada `unit_<Classe>.cpp` possui `void run_unit_test_<Classe>(void)`,
  que invoca todos os testes da classe.
- Funcoes de escopo global sao testadas por `void unit_<funcao>(void)` em
  `unit_tests.h` / `unit_tests.cpp`, com `void run_unit_test_globals(void)`.
- `test/unit/main.cpp` inclui todos os cabecalhos e chama cada
  `run_unit_test_...()`.
- As verificacoes usam `assert`. Uma falha interrompe o programa e mostra
  o arquivo, a linha e a condicao. O Makefile compila os testes com
  `-UNDEBUG` para que os `assert` nunca sejam desligados.

| Arquivo | Testes | Destaques |
| --- | --- | --- |
| `unit_tests` | 3 | `executarDemonstracao`, `descreverArvore` e `executarDemonstracaoRede` |
| `unit_Handle` | 4 | template: o exemplo `s3("tiago")`, `s4("antonio")`, `s3 = s4`, `s3 = s3` do professor |
| `unit_Body` | 5 | template: contagem de referencias e `delete this` em zero |
| `unit_ContadorHandleBody` | 9 | contadores de depuracao |
| `unit_Restaurante` | 6 | forma canonica e acessores |
| `unit_Usuario` | 9 | conferencia de senha |
| `unit_Sessao` | 6 | sessao encerrada e copia invalidada no sistema |
| `unit_Oferta` | 18 | validacao de campos, reserva e restauracao do saldo, `clonar()` |
| `unit_Reserva` | 16 | estados Pendente, Cancelada e Retirada, `clonar()` |
| `unit_ResumoIndicadores` | 4 | forma canonica |
| `unit_SistemaSaveFood` | 18 | SB01 a SB06, reserva concorrente (secao 3.3) e `nome()` |
| `unit_SistemaComposto` | 22 | arvore de 3 niveis e cadeia de 6, ciclos, pai unico, agregacao, encaminhamento, traducao de IDs e concorrencia pela raiz |
| `unit_ServicoAutenticacao` | 6 | entrar e sair |
| `unit_ServicoAcesso` | 5 | perfil e restaurante de vinculo |
| `unit_ServicoOfertas` | 7 | SB01 e SB02 |
| `unit_ServicoReservas` | 7 | SB03 e SB04 |
| `unit_ServicoRetiradas` | 6 | SB05 |
| `unit_ServicoIndicadores` | 5 | SB06 |
| `unit_FabricaSistema` | 3 | fabrica nao instanciavel; sistemas novos e independentes; `criarSistemaComposto` |
| `unit_FabricaServicos` | 7 | cada fabrica entrega a implementacao certa ligada ao sistema e a sessao |

**Verificacao do uso do template.** Em toda classe handle, os testes
`unit_<Classe>_copyConstructor`, `unit_<Classe>_assignmentOperator` e
`unit_<Classe>_destructor` usam `apoio_handle_body.h`, que repete o roteiro
do `main.cpp` do professor e confere os contadores: a copia cria 1 handle e
nenhum body e compartilha o body; `s3 = s4` libera exatamente os bodies de
`s3` e faz `s3` usar o body de `s4`; `s3 = s3` nao muda nada; o body so e
destruido com o ultimo handle; e ao sair do escopo nada sobra. No final,
`main.cpp` exige `Created handles == Deleted handles` e
`Created bodies == Deleted bodies` para a execucao inteira.

O teste `unit_SistemaSaveFood_reservar` reproduz a secao 3.3 do Projeto da
API: uma oferta com 4 unidades e dois consumidores pedindo 3 unidades ao
mesmo tempo, em duas threads, repetido 200 vezes. Exatamente uma reserva e
aceita, o saldo nunca fica negativo e o cancelamento do vencedor devolve as
3 unidades uma unica vez.

Os metodos privados de `SistemaSaveFood` (`prepararContasDemo` e
`usuarioDaSessaoSemLock`) e o construtor privado de `Sessao` sao testados
indiretamente, pelo construtor do sistema e por `entrar`.

## Testes funcionais

Sao testes de caixa-preta: criam o sistema com `FabricaSistema` e os
servicos com `FabricaServicos`, usando so as interfaces publicas.
Cada fluxo e implementado em uma funcao separada, declarada em
`test/funcional/funcional_tests.h` e definida em
`test/funcional/funcional_tests.cpp`:

| Funcao | Caso de uso | CT-01 | CT-02 |
| --- | --- | --- | --- |
| `testeReservarQuantidade` | SB03 | Reserva 2 de 5; saldo 3 e situacao Pendente. | Com saldo 1, reserva de 2 recusada sem novo registro. |
| `testeCancelarReserva` | SB04 | Reserva propria de 2 cancelada; saldo 3 volta a 5. | Novo cancelamento recusado; saldo continua 5. |
| `testeConfirmarRetirada` | SB05 | Gerente A confirma 2 unidades, 1 kg e R$ 24; situacao Retirada. | Gerente A nao confirma reserva do restaurante B; dados intactos. |
| `testeRedeDeSistemas` | Composite | A rede (3 niveis) e usada como um unico sistema: catalogo unido, reserva e retirada encaminhadas, indicadores na raiz. | Ciclo e segundo pai recusados; a cidade so enxerga a propria subarvore. |

## Compilacao

No Linux, com `g++`, abra o terminal dentro da pasta `SaveFood`:

```bash
make            # gera as 3 bibliotecas .so e os 3 executaveis em bin/
make test       # executa os testes unitarios e funcionais
make simbolos   # quantidade de simbolos exportados por componente
./bin/savefood
```

Os executaveis procuram as bibliotecas na propria pasta `bin/` (rpath `$ORIGIN`).

No Windows, com MinGW-w64 (C++17 e threads POSIX), execute
`compilar_windows.bat`. O script gera as tres DLLs (com as bibliotecas de
importacao `.dll.a`) e os tres `.exe` em `bin/`, e executa os testes. As DLLs
precisam ficar na mesma pasta dos `.exe`. O projeto nao depende de bibliotecas externas, somente de C++17 e threads.

## Documentacao (Doxygen e Graphviz)

Com Doxygen e Graphviz instalados e no PATH:

- Linux: `make docs`
- Windows: `gerar_documentacao.bat` (gera e abre `doc/html/index.html`)

O `Doxyfile` le `src`, `test` e este README e grava em `doc/html`.
Os graficos `doc/graficos/composite.svg` (padrao Composite),
`doc/graficos/handle_body.svg` (idioma Handle/Body),
`doc/graficos/camadas.svg` (arquitetura em camadas),
`doc/graficos/dependencias.svg` (includes entre os arquivos) e
`doc/graficos/classes.svg` (classes, interfaces e fabricas) foram gerados pelo
Graphviz a partir dos arquivos `.dot` da mesma pasta.

## Forma canonica

Com Handle/Body, a forma canonica dos handles delega ao template: o
construtor cria o body, a copia e a atribuicao compartilham o body e o
destrutor libera uma referencia. Os bodies nao sao copiaveis (regra do
`Body` do professor); para copiar dados existe `clonar()`.

As classes concretas `Restaurante`, `Usuario`, `Sessao`, `Oferta`, `Reserva`,
`SistemaSaveFood` e os seis servicos possuem construtor padrao, construtor
de copia, operador de atribuicao e destrutor, todos definidos no `.cpp`
(onde o body e um tipo completo). O `std::mutex` do sistema fica no body,
entao copiar um `SistemaSaveFood` apenas compartilha o mesmo sistema.
As interfaces declaram construtores e atribuicao como `protected`, para que
so as implementacoes possam usa-los.
Copias de servicos compartilham o sistema de origem, sem possuir sua memoria;
o sistema deve permanecer vivo enquanto os servicos o utilizam.

## API alinhada ao Projeto da API (Sprint 2)

- `ServicoAutenticacao`: `entrar`, `sair`.
- `ServicoAcesso`: `permitir` (verificacao auxiliar; cada operacao tambem valida a sessao).
- `ServicoOfertas`: `publicar`, `consultar`, `detalhes`.
- `ServicoReservas`: `reservar`, `minhasReservas`, `cancelar`.
- `ServicoRetiradas`: `listar`, `confirmar`.
- `ServicoIndicadores`: `obterResumo`.

As operacoes preservam seus retornos: `false` para recusas, `0` para
publicacao recusada, sessao inativa para login recusado, `-1` para saldo
inacessivel e colecoes vazias ou resumo zerado para consultas sem acesso.

## Contas ficticias de demonstracao

| Papel | E-mail | Senha |
| --- | --- | --- |
| Gerente (restaurante 1) | `gerente@savefood.demo` | `gerente123` |
| Consumidor 1 | `consumidor@savefood.demo` | `consumidor123` |
| Consumidor 2 | `consumidor2@savefood.demo` | `consumidor123` |
| Gerente (restaurante 2) | `gerente2@savefood.demo` | `gerente123` |

## Limites desta versao

- Dados em memoria: o programa e uma demonstracao funcional, sem banco de dados.
- O hash simples de senha serve apenas para contas ficticias do exercicio;
  em producao deve ser substituido por Argon2id, scrypt ou PBKDF2.
- Pagamento e informado pelo gerente na retirada, sem integracao financeira.
- Retiradas parciais sao recusadas enquanto a regra nao for definida.
- Doacoes, expiracao e cadastro aberto estao fora do MVP implementado.
- Os dados de retirada ficam na propria `Reserva`; o modelo ER preve uma
  entidade `Retirada` separada, que ainda nao foi implementada.
- Composite: os IDs de restaurante e de consumidor continuam sendo os do
  sistema local (so os IDs de ofertas e reservas sao traduzidos pela rede);
  a montagem da arvore (`adicionar`/`remover`) deve ser feita antes do uso
  concorrente.

Os testes usam exclusivamente dados de demonstracao.
