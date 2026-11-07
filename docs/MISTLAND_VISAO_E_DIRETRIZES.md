# MistLand — Visão de produto e diretrizes de modernização

**Checkpoint de design:** C07-DESIGN • 2026-11-06  
**Fonte:** decisões do projeto MistLand discutidas com o criador.  
**Estado:** documento de direção e planejamento; os sistemas descritos aqui NÃO devem ser interpretados como já implementados.

## 1. Visão central

MistLand será um **MMORPG de mundo aberto, aventura, exploração e fantasia com linguagem visual e narrativa de anime**, construído em Unreal Engine 5.8 para PC, Android e iOS.

**Regra de ouro: o mundo é o jogo.** O objetivo é abandonar o ciclo "abrir menu → teleportar até chefe/modo → repetir atividade" e fazer o conteúdo existir fisicamente no universo. O jogador explora, descobre pistas, aprende padrões, supera perigos e recebe recompensas relevantes.

**Ciclo central:** Explorar → Descobrir → Aprender → Superar → Ser recompensado.

**Princípios inegociáveis:**
1. Reaproveitar a *profundidade de conteúdo* do cliente/servidor originais, **não** seus desequilíbrios, P2W ou inflação de poder.
2. Vários mundos/continentes muito grandes, com civilizações e culturas fictícias distintas, cada um com progressão, histórias, eventos e biomas próprios.
3. Quase todo conteúdo — chefes, masmorras, arenas, atividades, eventos, profissões, guildas — deve ter **localização e contexto físicos**, não um botão de acesso instantâneo.
4. Dificuldade recompensadora e descoberta não mastigada, mas com pistas coerentes e feedback justo; não punir o jogador com informação arbitrariamente oculta.
5. Progressão profunda **sem números absurdos**, valorizando habilidade, escolhas, especializações e conhecimento.
6. Direção artística cinematográfica de fantasia anime, com identidade visual original; não copiar mapas, personagens, arte, narrativa nem elementos protegidos de outras franquias.
7. O mundo deve ter memória: ações individuais e coletivas podem produzir consequências persistentes, sem bloquear permanentemente conteúdo essencial.

## 2. Mundos culturais e escala

Planejar o universo para **múltiplos mundos enormes**. O primeiro grande mundo será o **Mundo Oriental**, usando o mapa definitivo já salvo como `Content/Maps/MistLand_World.umap`.

Conceitos candidatos, sujeitos a direção artística e pesquisa:
- **Terras da Névoa — Oriental:** montanhas, florestas, templos, cidades, exploração vertical, técnicas ancestrais, mistérios históricos.
- **Terras do Inverno — Nórdico:** fiordes, geleiras, fortalezas, clãs, expedições, clima severo.
- **Império das Areias — Desértico:** oásis, cidades soterradas, arqueologia, rotas comerciais, tempestades.
- **Reino Esquecido — Florestas tropicais:** selvas densas, rios, ruínas, cavernas, conhecimento da natureza.

São **nomes e propostas provisórios**, não canon fechado. Desenvolver culturas ficcionais com pesquisa cuidadosa, evitando colagem superficial ou estereótipos.

**Escala almejada:** mundos principais comparáveis em sensação e extensão a grandes aventuras de mundo aberto; como referência inicial de planejamento, cerca de **64 km² por continente principal** (ex.: 8 × 8 km). Isso é **meta aspiracional**, não requisito de produzir área vazia nem dimensão já implementada. Densidade de conteúdo, leitura espacial, desempenho e tempo de travessia prevalecem sobre quilometragem. Outros mundos podem ter formas e áreas diferentes.

**Produção incremental:** construir uma região **definitiva e expansível** de aproximadamente 2 × 2 km como primeiro recorte de qualidade, dentro do mesmo mundo; não criar protótipos descartáveis ou mapas paralelos para testes. Priorizar travessia divertida, pontos de interesse reconhecíveis, segredos e descobertas antes de expandir superfície.

Na Unreal, planejar World Partition, streaming, HLOD, distância de desenho e configurações escaláveis para PC e mobile. **World Partition carrega conteúdo e NÃO distribui automaticamente a simulação MMO entre servidores.** Capacidade de jogadores, persistência e particionamento de simulação exigem projeto de rede próprio.

## 3. Progressão por mundos, sem inflação

A progressão será **global + cultural + horizontal**:
- **Global:** nível/atributos-base com limites de potência e balanceamento de longo prazo.
- **Por mundo/cultura:** reputação, histórias, conhecimento, técnicas, travessia, especializações, profissões e segredos locais.
- **Por exploração:** mapas descobertos, rotas, atalhos conquistados, ruínas, inscrições, perigos compreendidos.
- **Por grupo/guilda:** influência regional, projetos coletivos, investigação e conquistas.
- **Por equipamento:** escolhas de build, resistências situacionais, sinergias e trade-offs, sem substituição incessante de todos os itens por números superiores.

Um jogador veterano terá **mais possibilidades**, não multiplicadores de dano descontrolados. Novos jogadores devem ter caminhos viáveis para explorar e participar. Evitar que todas as regiões virem simples corredores de níveis obrigatórios.

**Diretrizes preliminares de combate/itens:**
- Evitar escalonamento exponencial e a combinação indiscriminada de bônus provenientes de dez sistemas.
- Definir um orçamento de poder por personagem e fontes de atributos auditáveis no servidor; usar limites, retorno decrescente e trade-offs.
- Equipamentos compartilháveis entre classes quando adequado; atributos/afixos aleatórios e raridades com faixas claras; itens não identificados continuam sendo uma proposta relevante; cosméticos/skins controlam o visual de equipamento, separadamente dos atributos.
- O número **20–30%** de diferença de desempenho entre builds comparáveis de mesmo patamar é **somente hipótese inicial para discussão/testes**, não regra congelada nem aplicável indiscriminadamente a PvP, PvE ou diferentes papéis.
- Balanceamento considera tempo de combate, mobilidade, mecânicas, contribuição em grupo, cura, mitigação e controle, não apenas DPS e "poder" agregado.
- Habilidades por classe devem ser modulares; referência prévia de planejamento: **4 habilidades + 1 ultimate**, com espaço para construções alternativas (ex.: suporte cura/híbrido/dano sem virar mago superior a todos).

## 4. Exploração e combate — inspiração em aventuras como Zelda: Breath of the Wild

Usar **inspiração em liberdade e resposta dos controles**, nunca reprodução literal de conteúdo de terceiros.

**Locomoção:** corrida, pulo, esquiva, escalada, natação, planador, montarias e resistência (stamina); arquitetura de controles unificada para teclado/mouse, controle e touch. Movimento responsivo e animações legíveis, sem automatizar a aventura.

**Combate:** leitura de ataques, esquiva, parry, janelas de punição, posicionamento, combos, ataques carregados, habilidades de classe e encontros de grupos. A execução hábil importa mais do que uma diferença gigante de atributos. Regras e resultados críticos autoritativos no Dedicated Server Unreal.

**Descoberta:** trilhas visuais, sons, arquitetura, NPCs, lendas, fenômenos climáticos, diários, mapas incompletos, itens e inscrições. Sem marcadores automáticos para todo segredo; oferecer informação suficiente para investigar e aprender. Sistemas de acessibilidade podem melhorar legibilidade sem entregar soluções.

**Dificuldade justa:** inimigos perigosos são sinalizados de maneira coerente; fracasso deve ensinar. Premiar exploração, preparação, leitura de padrões, persistência e cooperação; evitar artificialidade, grind obrigatório ou mecânicas de tentativa e erro sem pistas.

## 5. Todo conteúdo é físico e contextualizado

A UI serve para **consultar, administrar e organizar**, não para pular o mundo.

| Sistema do legado | Integração desejada ao universo |
| --- | --- |
| Boss / world boss | Territórios e habitats reais, pistas, pré-condições e deslocamento |
| Fuben / masmorras | Entradas físicas em ruínas, cavernas, templos, fortalezas; interior pode ser instanciado |
| Arena / PvP / modos competitivos | Coliseus, arenas e fronteiras visitáveis; partidas podem rodar em instâncias isoladas |
| Guild / guild fight | Sedes, fortalezas, territórios, política e eventos presenciais |
| Fishing / profissões | Lagos, rios, portos, mercados e recursos locais |
| Market / trade | Comércio contextualizado em assentamentos, sem sacrificar acessibilidade básica |
| Quests / story | NPCs, pistas, investigação, locais, consequências e relações |
| Eventos / atividades | Ocorrências geográficas e narrativas, não apenas pop-ups, agendas e menus |

Permitir **viagem rápida conquistada** e meios de transporte dentro do mundo quando compatíveis com a exploração; a regra "sem botão para ir ao boss" não exige caminhada vazia interminável nem perder tempo em trajetos já dominados. Para novas descobertas, chegar ao lugar faz parte da aventura.

## 6. Eventos condicionais e mundo persistente

Eventos devem emergir da combinação de condições e estados do universo, não apenas de relógios fixos:

- horário e fase narrativa **quando fizer sentido**;
- clima e fenômenos ambientais;
- território, influência e atividades de facções;
- descoberta coletiva, inscrições, pistas e artefatos;
- progresso de missões, expedições, guildas e comunidades;
- estado anterior da região e consequências de eventos passados.

**Exemplo hipotético: "Despertar do Templo Celestial"**
1. Jogadores encontram e interpretam inscrições espalhadas pelas montanhas.
2. Uma facção perde o controle de um santuário.
3. Surge um fenômeno ambiental extraordinário.
4. Uma relíquia é levada ao templo.
5. O templo desperta, altera inimigos, paisagem e acesso a uma atividade; decisões posteriores conduzem a diferentes estados regionais.

A sequência é **exemplo de design**, não evento implementado ou canon final.

**Escalas:** pessoais, grupos, regionais e mundiais. Alguns eventos devem ser realmente raros, mas seu conhecimento, vestígios, registros ou variações posteriores precisam permitir participação de quem não estava online. Não incentivar FOMO extremo, impossibilidade permanente de completar histórias básicas ou monopólio de guildas.

**Requisitos técnicos do futuro Event Director (subsistema, não novo executável obrigatório):**
- condições avaliadas em lógica autoritativa;
- máquina de estados documentada (dormindo → pistas → elegível → ativo → consequências → recuperação/novo ciclo);
- persistência de estado, mudanças e histórico;
- idempotência e proteção contra disparos duplicados, exploits e griefing;
- limites de concorrência, cooldowns contextuais e possibilidade de recuperação administrativa;
- telemetria e instrumentos para os desenvolvedores verificarem gatilhos e resultados;
- sincronização correta com instâncias e regiões, sem supor que o cliente decide o evento.

## 7. Reutilização sistemática do cliente original

**Fonte de referência:** cliente Unity com C#, Lua, prefabs, imagens, animações e dados; servidor C++ e SQL originais. Na Unreal 5.8 não há compatibilidade direta de execução dos prefabs Unity/Lua/C#: estudar comportamento, dados, regras, dependências, apresentação e fluxos, e reimplementar nativamente em C++/Blueprints/UMG.

**Módulos identificados em inventário inicial dos arquivos originais** (existência de arquivos NÃO garante qualidade, funcionamento ou fórmulas já validadas):
- `forge` (strengthen, gem, quality, upstar e subinterfaces), `four_grade_equip`, `equiment_suit`;
- `boss`, `fuben`, `arena`, `fight`, `guild`, `guild_fight`;
- `map`, `mapfind`, `fishing`, `market`, `trade`, `task`, `story`;
- `guaji` (autofarm), `vip`, `first_charge`, `directpurchase`, `single_recharge`, `recharge_rank`, `repeat_recharge` e outros módulos de monetização;
- `revive`, `littlepet`, `scene`, `mainui`, `player`, `playpawn`, `activity` e atividades sazonais.

**Política de triagem de cada sistema:**
1. **Preservar** se acrescenta profundidade, significado ou variedade (ex.: inventário, guildas, profissões, drops, pesquisa, exploração).
2. **Reprojetar** se a ideia é boa, mas se apoia em números inflados, UI de teleporte, grind automático, excesso de moedas ou sistemas redundantes.
3. **Descontinuar/substituir** quando vender poder, criar dependência de gasto, automatizar toda a atividade ou duplicar outro sistema sem finalidade clara.

Cada porte deve responder: objetivo para o jogador, ponto físico no mundo, dependências, regras originais verificadas, impacto sobre o teto de poder, risco econômico/P2W, versão modernizada, persistência e autoridade do servidor.

Não copiar automaticamente fórmulas do legado ou declarar que os seus bônus foram auditados antes de conferir código e tabelas.

## 8. Política anti-P2W

**Não vender poder de combate, vantagem competitiva exclusiva ou atalhos pagos para conteúdo fundamental.**

Fontes de receita candidatas: cosméticos, aparências de montarias, trajes, efeitos visuais cuidadosamente limitados, decoração de casas, personalização social. Desenhar a economia de forma que moeda premium não possa ser convertida livremente em poder competitivo por vias indiretas (ex.: mercado, aceleração de recursos ou upgrades).

Evitar sistemas VIP de atributos, rankings de recarga, venda direta de equipamento superior, bônus cumulativos exclusivos, caixas aleatórias de poder e eventos cuja condição real seja pagar. Itens cosméticos e personalização não devem comprometer legibilidade do combate.

## 9. Direção de experiência e narrativa

- Personagens, cidades e cenários originais com atmosfera de **anime de aventura**: cinematografia, arcos narrativos, NPCs memoráveis, festivais, cotidiano, descoberta e reações sociais.
- Cada continente possui culturas, conflitos e mistérios próprios; eventos ou escolhas podem provocar efeitos **entre mundos**.
- Mundo "vivo": NPCs com rotinas, cidades que reagem a conquistas, estradas afetadas por perigos, regiões que registram eventos.
- Fantasia de exploração: enxergar algo distante e poder tentar chegar até lá; tempo gasto explorando deve ser valioso mesmo sem derrotar chefe.
- A dificuldade não é esconder informação aleatoriamente; ambientação deve dar pistas, e recompensas devem reconhecer descoberta real.

## 10. Arquitetura e restrições do projeto

**Repositórios e responsabilidades atuais:**
- `liupohd/MistLand_Client`: Unreal Engine 5.8, mapa, personagem, gameplay, UI e Dedicated Server autoritativo.
- `liupohd/MistLand_Server`: LoginServer, GatewayServer, InstanceManager, Launcher e serviços de backend.
- `liupohd/htdocs`: site/API.

**Estado técnico conhecido na data:** C06 compilado pelo desenvolvedor nos dois projetos; cliente possui integração de registro READY no GameMode de servidor; mapa `MistLand_World.umap` enviado em checkpoint posterior. **Ainda não há comprovação de Dedicated Server empacotado, gameplay multiplayer completo, login autenticado, mundos culturais implementados ou Event Director funcional.**

O InstanceManager gerencia instâncias/processos. A presença de arenas e masmorras dentro do mundo não impede que seus interiores e partidas sejam instanciados. É indispensável planejar persistência, transições de instância, handoff, limites de capacidade e o tratamento de eventos globais, sem duplicar simulação autoritativa no backend externo.

**Fluxo do desenvolvedor:** trabalhar diretamente na branch `main`, commits/checkpoints sequenciais, sem feature branches, sistemas espelhados, projetos de teste apartados ou arquivos descartáveis. O desenvolvedor sincroniza os commits publicados e compila localmente no Unreal Editor/Visual Studio. Cuidar do Git LFS; arquivos `.umap` estão atualmente fora dele, mas `.uasset` permanece sujeito a limites de cota.

## 11. Prioridades de implementação (proposta, não promessa de entrega)

1. **Inventário e auditoria do legado:** mapear sistemas Lua/C#/servidor/SQL por categoria e dependências; detectar multiplicadores, fontes pagas, modos e portais.
2. **Documento único de atributos/economia:** definir fontes de poder, limites, raridades, afixos, identificação, materiais e custos; regras de PvE/PvP.
3. **Experiência de locomoção no mundo real:** personagem nativo, controles PC/mobile, câmera, corrida, pulo, esquiva, stamina, escalada e planador; replicação autoritativa.
4. **Uma região oriental definitiva e densa:** assentamento, trilha, montanha, ruínas, masmorra física e chefe com pistas/condições.
5. **Integração dos sistemas legados reformulados:** inventário, equipamento, forja, combate, quests, NPCs, guildas e atividades geográficas.
6. **Persistência/eventos condicionais:** estados locais e mundiais, descobertas, consequências, proteção contra exploits.
7. **Expansão para novos mundos culturais:** reutilizar fundamentos, mas criar histórias, desafios e geografias próprios de cada mundo.

**Critério de qualidade:** a região inicial deve ser divertida mesmo sem teleporte para chefes, sem botões de atividades e sem números inflados. O jogador precisa aprender o mundo e querer explorá-lo.


## 12. Furtividade ambiental (diretriz futura, ainda não implementada)

**Decisão de design:** aproveitar o agachamento nativo do personagem como entrada para um sistema de *stealth*, e futuramente distinguir agachar de deslizar. Furtividade não significa invisibilidade automática: o jogador manipula **linha de visão, cobertura, ruído, iluminação, distância, atenção do inimigo e velocidade de locomoção**.

- **Movimento:** andar agachado reduz a assinatura sonora e visual; correr produz mais ruído; deslizar terá ruído inicial alto e poderá chamar a atenção, mas ajuda a escapar e atravessar espaços baixos. A transição correr → deslizar deve ser contextual, não conflitar com o comando normal de agachar.
- **Cenário:** arbustos, pedras, desníveis, sombras e obstáculos oferecem cobertura quando fisicamente coerentes; o posicionamento importa mais do que um botão de camuflagem. Luz e clima podem alterar percepção, mas sem tornar jogadores permanentemente invisíveis.
- **IA PvE:** estados claros de patrulha → suspeita/investigação → alerta → procura → retorno; NPCs investigam última posição vista/ouvida. O jogador deve compreender o risco por pistas visuais e sonoras.
- **Gameplay:** infiltração em fortalezas, resgate de NPCs, caça, emboscadas e caminhos opcionais de exploração. Evitar exigir stealth em todas as classes ou invalidar estilos de combate direto.
- **MMORPG e segurança:** detecção, informação relevante de cobertura e decisões de IA resolvidas pelo **servidor autoritativo**; cliente só exibe feedback. Separar regras de NPCs das regras de PvP para evitar furtividade sem contrajogo.
- **Acessibilidade e legibilidade:** feedback de suspeita/alerta, ruído aproximado e risco de exposição; opções de dificuldade e ajustes visuais sem confundir pistas com interface de teleporte.
- **Animação futura:** estados crouch idle/walk, começar/parar slide, levantar, transição entre superfícies. O mannequin atual é temporário; retarget para MetaHuman deve reaproveitar estados de gameplay e evitar duplicar lógica.

**Sequência pretendida (não concluída):** primeiro validar agachamento/cápsula e animações → construir deslize com física/colisão/predição de rede → protótipo de percepção PvE em uma região real → missões e eventos de furtividade → balanceamento de PvP, mobile e otimização de instâncias. O C11 é apenas o primeiro fundamento físico e **não inclui detecção de IA nem slide**.

---

Este documento é a referência de visão do MistLand para os próximos checkpoints. Atualizar por decisões explícitas do criador; alterações de balanceamento e escopo devem ser registradas, não presumidas como definitivas.
