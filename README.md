# MistLand Client — Unreal Engine 5.8 (C08)

Novo projeto nativo Unreal para Windows PC, Android e iOS. Gameplay autoritativo em Dedicated Server Unreal, backend modular independente no repositorio MistLand_Server.

## Integracao GameWorld ↔ InstanceManager
O arquivo MistLand_ClientServer.Target.cs configura o alvo dedicado. O GameMode nativo AMistLandWorldGameMode e selecionado no servidor pela chave GlobalDefaultServerGameMode em Config/DefaultEngine.ini.

Quando o mapa de um Dedicated Server chega a StartPlay, esse GameMode le os argumentos -InstanceId, -port e -InstanceToken fornecidos pelo InstanceManager e envia READY para 127.0.0.1:42030. Aguarda a resposta READY_ACK. O codigo nao tenta registrar instancias de clientes comuns.

**Importante:** StartPlay indica que a logica do GameMode comecou, nao comprova que o mundo esta acessivel pela rede externa. O servidor precisa ser compilado e ter seu mapa com conteudo preparado (cook). O mapa inicial Content/Maps/MistLand_World.umap ja foi publicado. C08 adiciona o primeiro personagem C++ jogavel e controles de exploracao, mas ainda nao implementa login autenticado ou avatar visual.

## Compilacao dedicada
A documentacao oficial da Unreal 5.8 para Dedicated Servers orienta usar uma versao da Unreal compilada a partir do codigo-fonte. Depois de vincular o .uproject a engine fonte e definir um mapa do jogo em Project Settings > Maps & Modes > Server Default Map, selecione Development Server e compile o alvo MistLand_ClientServer. Cook do conteudo de servidor e empacotamento sao necessarios.

O InstanceManager do backend usa MISTLAND_UNREAL_SERVER_EXE para localizar o executavel empacotado se ele nao estiver no diretorio dos servicos. Nao copie apenas o .exe se o pacote depende de outros arquivos.

## Referencia original
[Cliente Unity/Lua no Drive](https://drive.google.com/drive/folders/1MNH3b4CupIHGVauCfI_1LAyOssnd3T6d), [servidor original](https://drive.google.com/drive/folders/1ijPrDOJjCa81KInbKTTZGwIhN5o1Xkzo) e [sistema web e SQL](https://drive.google.com/drive/folders/1lNZt5LVW_LCDcNGboiV5j082x1jZ7Y1n) sao referencia para reimplementacao nativa.

## Visao e diretrizes de design
A referencia para os proximos checkpoints esta em [docs/MISTLAND_VISAO_E_DIRETRIZES.md](docs/MISTLAND_VISAO_E_DIRETRIZES.md): varios mundos culturais enormes, exploracao fisica sem teleportes de menu para chefes, gameplay de aventura, eventos condicionais e persistentes, reciclagem dos sistemas originais, anti-P2W e controle da inflacao de poder. Este texto e planejamento, nao uma lista de funcionalidades ja entregues.

## L00 — Retomada do porte original
[Plano de migração do cliente original](docs/MISTLAND_PORTE_LEGADO.md): auditoria inicial das regras reais de inventário, equipamentos e skills, alinhada ao backend. Sem novas mecânicas paralelas nem novos assets; este checkpoint ainda não implementa gameplay legado.

## C13 — Agachamento temporariamente desativado
Decisão de projeto: o agachamento e as animações MoCap foram **pausados**, sem apagar o código nem as ideias de slide/stealth. Com `CharacterMovement.bCanCrouch=false`, C/Ctrl não altera a câmera ou a colisão. Para voltar a integrar as animações, reabilitar o recurso e validar multiplayer no PC; não há novos `.uasset` neste commit.

## C12 — Preparação de animação de agachamento
[C12 — Guia de animação real](docs/MISTLAND_C11_AGACHAMENTO.md): estado nativo de agachamento e velocidade horizontal expostos ao Animation Blueprint; roteiro para adicionar clips gratuitos de crouch idle/walk via retarget e blend sem criar outra classe jogável. **A integração visual com .uasset ainda precisa ser feita localmente no Editor.**

## C11 — Agachamento
[C11 — Agachar agora, deslizar depois](docs/MISTLAND_C11_AGACHAMENTO.md): crouch nativo de Unreal com redução de cápsula, velocidade de agachamento, câmera suavizada e atalhos Ctrl/C/analógico. **Teste no editor confirmou que o Manny continua em pé (apenas a câmera abaixa)**. Integração no `ABP_Unarmed` com animações de agachar está pendente; slide e stealth também.

## C10 — Visual temporário Manny
[C10 — Manny até a fase MetaHuman](docs/MISTLAND_C10_MANNY.md): o personagem C++ pode carregar SKM_Manny_Simple e ABP_Unarmed (UE 5.8), com fallback para o pacote antigo. É necessário adicionar os assets no Editor; os arquivos binários não foram publicados por causa da cota LFS. A substituição pelo avatar definitivo preservará nossa base de gameplay.

## C09 — Ajuste do controle e da câmera
[C09 — Polimento de movimento](docs/MISTLAND_C09_MOVIMENTO.md): perfil de aceleração/frenagem, controle direcional, zoom, câmera responsiva, sensibilidade independente de frame rate para mouse e controle e esquiva direcionável com validação do servidor. **Sem compilação C09 local confirmada; sem modelo/animacao 3D.**

## Checkpoint de desenvolvimento
[C08 — Base de exploracao](docs/MISTLAND_C08_EXPLORACAO.md): CharacterMovement nativo, camera, Enhanced Input, salto, sprint, esquiva e stamina autoritativa. **Compilacao C08 ainda nao confirmada localmente**, requer sincronizar e abrir na Unreal. Ainda sem mesh/animacao, HUD de toque, integracao de login ou dedicado empacotado. Sem projetos, branches ou sistemas de teste paralelos.

## C14 — Primeira camada da gameplay de combate
[Trava de câmera e entradas de habilidades](docs/MISTLAND_C14_COMBAT_CAMERA_INPUT.md): Tab/gamepad seleciona um ator marcado como `MistLandCombatTarget` com visão livre; a câmera acompanha suavemente. Mouse esquerdo, 1–4 e R encaminham somente entradas de apresentação (básico + 4 skills + ultimate); sem dano, custo ou RPC até obter habilidade e personagem autenticado no Dedicated Server. Sem assets extras ou alterações nos servidores.

## C15 — Combate de movimento e troca de alvo
[Gameplay C15](docs/MISTLAND_C15_COMBAT_STRAFE_TARGETS.md): strafe sincronizado via CharacterMovement/servidor, Q/E e D-pad para trocar alvo, perda de trava após oclusão persistente, evento local para marcador do HUD. Preserva C14, sem dano, sem MP, sem skill simulada e sem mexer no servidor externo.

## C17 — Esquiva com deslocamento sustentado
[Esquiva C17](docs/MISTLAND_C17_ESQUIVA_DISTANCIA.md): além de elevar o impulso horizontal para 2500, mantém frenagem de chão reduzida por 0,42 s durante a esquiva autorizada pelo servidor; restaura os valores anteriores automaticamente. Cooldown e stamina permanecem iguais. Teste no PIE e multiplayer pendente.

## C19 — Câmera de combate e troca pela roda
[C19 — enquadramento dinâmico do lock-on](docs/MISTLAND_C19_COMBAT_CAMERA.md): FOV/ombro/distância ajustados com interpolação; ao destravar, o zoom livre do jogador é restaurado. Roda do mouse alterna alvos com lock-on e controla zoom sem alvo. Esquiva C18 permanece intacta.

## C20 — Correção de zoom com alvo travado
[C20 — zoom manual e aproximação automática](docs/MISTLAND_C20_CORRECAO_ZOOM_LOCK.md): a roda controla zoom em qualquer estado; Q/E e D-pad continuam alternando alvos. Com lock-on a câmera aproxima ao chegar perto do alvo (até 185 cm por padrão), mantendo um ajuste manual independente e retornando ao zoom anterior após destravar. Esquiva C18 preservada.

## C21 — Direção da esquiva e estado de animação
[C21 — esquiva diagonal](docs/MISTLAND_C21_ESQUIVA_DIRECIONAL.md): Alt considera os dois eixos ativos (W+D/S+A/analógico) e, ao soltar os comandos, volta a esquivar para a frente da câmera; as animações podem ler o dodge já replicado e a direção local. Mantidos C18 e C20.

## C22 — Integração do Animation Blueprint do Manny
[C22 — dados nativos de locomoção e quatro Montages opcionais](docs/MISTLAND_C22_ANIMACAO_COMBATE.md): nova classe UAnimInstance lê velocidade, strafe, salto e dodge já existentes; um AnimBP local pode ser duplicado/reparentado para usá-la. Sem .uasset personalizado, permanece o ABP_Unarmed original. C18/C20/C21 preservados.

## C23 — Cue de animação de esquiva sincronizado
[C23 — direção fixa e sequência da esquiva validada pelo servidor](docs/MISTLAND_C23_DODGE_ANIMATION_SYNC.md): repassa direção e contador juntos aos clientes para escolher a animação correta exatamente uma vez, sem depender da velocidade de um frame anterior. Mantém C18/C20/C21 e o fallback do Manny.

## C24 — Montages de esquiva tolerantes a latência
[C24 — relógio do GameState, cue com timestamp e alinhamento de Montage](docs/MISTLAND_C24_ANIM_DODGE_LATENCY.md): reprodução visual baseada no sinal autoritativo, mesmo se a janela replicada de movimento já terminou; ignora sinais velhos e inicia o clipe no ponto correto. Distância, zoom, direção e fallback Manny preservados.

## C25 — Registro ativo do mundo Unreal
[Contrato de heartbeat entre Unreal e InstanceManager](docs/MISTLAND_C25_INSTANCE_HEARTBEAT.md): GameMode dedicado registra READY ao iniciar, envia HEARTBEAT a cada 3s e tenta registrar novamente caso o canal local caia. Editor/PIE standalone ficam sem registro. Requer atualizar tambem o repo MistLand_Server, que expirara o READY apos 10s sem contato. O token continua apenas no handshake local; isto nao e autenticacao de usuarios.

## C26 — Auditoria de gameplay do cliente original
[C26 — matriz legado Unity x Unreal e ordem de porte](docs/MISTLAND_C26_AUDITORIA_GAMEPLAY_LEGADO.md): cenário/atores, combate, interação e loot, QingGong/montarias, missões, morte, inventário e HUD mapeados pelos fontes originais no Drive. Checkpoint exclusivamente documental: nenhuma mecânica, câmera, esquiva, backend ou asset alterado.

## C27 — Reativar crouch e ligar animações com sequências reais
[C27 — esquiva + crouch no AnimBP do Manny](docs/MISTLAND_C27_ESQUIVA_AGACHAR_ANIMACOES.md): C/Ctrl volta a agachar nativamente com rede/cápsula; AnimInstance lê postura e alterna Dynamic Montages de crouch idle/walk e esquiva direcional se clipes reais forem atribuídos. Requer Slot e `ABP_MistLand_Locomotion` locais para ver animações. Esquiva C18, câmera C20 e backend intactos.

## C28 — Checkpoint para retomar animações Game Animation Sample
[C28 — retomada GASP + QingGong](docs/MISTLAND_C28_CHECKPOINT_GASP_QINGGONG.md): projeto GASP 5.8 instalado; pastas Crouch e Avoidance identificadas; nenhuma animação migrada ainda. Retomada: escolher clipes reais de crouch idle/walk e esquivas no editor, migrar, retargetar e ligar ao AnimBP C27. Somente documentação, sem alterar gameplay.

## C29 — Rastreamento do boot original
[C29 — GameRoot / startup.lua / main.lua / init_ctrl.lua / play.lua](docs/MISTLAND_C29_BOOT_ORIGINAL.md): mapeado o boot Unity da pasta `Game/Scripts/Boot`, tela de loading e sequência até `LoginCtrl.StartLogin`; Unreal atualmente entra direto em `MistLand_World` pelo `Engine.GameInstance`. Somente auditoria, sem alterar gameplay ou servidores.

## C30 — Boot nativo persistente do cliente
[C30 — MistLandGameInstance](docs/MISTLAND_C30_BOOT_GAMEINSTANCE.md): a Unreal passa a usar um unico GameInstance com callbacks reais de carregamento de mapas, estado de boot e ciclo de vida; `MistLand_World` e a gameplay atual continuam abrindo normalmente. Sem login ou loading visual falsos; servidor, esquiva, crouch e câmera intactos.

## C31 — Loading real durante troca de mapa
[C31 — MoviePlayer e Slate no Boot](docs/MISTLAND_C31_LOADING_REAL.md): a transição real do mapa mostra MISTLAND / CARREGANDO MUNDO sem porcentagem fictícia, fecha automaticamente ao concluir; visual apenas em Standalone/packaged, sem interferir no Dedicated Server nem alterar o gameplay C30.

## C32 — Frontend de entrada do MMORPG
[C32 — Boot com tela inicial Entry](docs/MISTLAND_C32_FRONTEND_NATIVO.md): cliente e editor passam a iniciar no mapa Entry do Engine com tela Slate roxa/dourada e um botão de entrada local somente para desenvolvimento; o mundo e o Dedicated Server continuam em MistLand_World. Login real ainda não conectado; sem senha, usuário ou bypass de autenticação em Shipping.

## C33 — Primeira tela: verificador de atualizações
[C33 — arquitetura do atualizador pré-login](docs/MISTLAND_C33_ATUALIZACAO_BOOT.md): decisão de fluxo corrigida a partir de `init_ctrl.lua`, `update.lua` e `init_download.lua` do cliente Unity. Antes do login: verificar versões, baixar/aplicar recursos com integridade e só avançar após concluir; o repositório atual ainda não tem serviço de patch nem integração. Checkpoint documental, sem alteração de runtime.

## C34 — Origem de atualização no site original confirmada
[C34 — complemento do checkpoint C33](docs/MISTLAND_C33_ATUALIZACAO_BOOT.md): o Lua legado consultava `/api/getserverand003.php` no site `www/api` e recebia informações de versão e downloads. `version.txt` referencia `list.zip`. A cópia do PHP tem atualizações desativadas e envia um Lua em base64; o novo cliente não deve executar scripts recebidos pela rede. Apenas documentação, sem runtime alterado.

## C35 — Primeira verificação real de atualizações via site
[C35 — consulta HTTP e comparação de versões](docs/MISTLAND_C35_BOOT_API_UPDATES.md): cliente Unreal consulta manifesto da API no repositório `liupohd/htdocs` (site C02) ao abrir Entry, valida esquema/versões e distingue atualizado, atualização necessária e falha. Downloads e instalador ainda pendentes; evita sucesso falso e preserva botão local exclusivamente dev.

## C35 FIX — Recuperação de URL da API de atualização
[C35 FIX](docs/MISTLAND_C35_FIX_URL_INI.md): quando `GGameIni` do Editor não tiver as configurações puxadas do Git, usar `127.0.0.1` apenas em build não-Shipping e registrar avisos; Shipping exige configuração real. Verificação de versões pela API continua obrigatória.

## C36 — Tela de atualização separada do login/registro
[C36 — duas telas de boot](docs/MISTLAND_C36_TELAS_SEPARADAS.md): Entry exibe só atualização; quando site confirma `UpToDate`, troca automaticamente para uma tela independente de login/registro (ainda não integrada ao backend). Em erro, permanece na atualização. Gameplay e servidor preservados.

## C37 — Verificação automática e transição para o login
[C37 — fluxo automático no boot](docs/MISTLAND_C37_BOOT_AUTO_TRANSICAO.md): mantida a consulta automática ao site no Entry e a troca imediata ao login/registro em UpToDate; botão de retry aparece apenas em erro. Se há atualização de arquivos, login permanece bloqueado até existir downloader/instalador real.

## C38 — Login e Cadastro separados, com base no cliente PC original
[C38 — telas de conta](docs/MISTLAND_C38_LOGIN_REGISTRO.md): reimplementados login (usuario/senha) e cadastro (usuario/e-mail/senha/confirmar) na Unreal como paginas navegáveis, roxo/dourado; verificação web segue antes do login. Integração com autenticacao real ainda pendente, sem envio/cache de credenciais nem cadastro fictício.

## C39 — Contas do site conectadas ao Login/Cadastro Unreal
[C39 — formulários reais via PHP/MySQL](docs/MISTLAND_C39_ACCOUNT_HTTP.md): registro HTTP POST e autenticação web no site C03, tratamento de erros, sessão web somente em memória. Sem login fake nem acesso ao WorldServer antes de autenticação própria do LoginServer.

## C40 — Auditoria do fluxo original de seleção/criação de personagens
[C40 — análise dos Lua e prefabs originais](docs/MISTLAND_C40_AUDITORIA_PERSONAGENS_LEGADO.md): fluxos SC RoleList/Create/Enter, UI de seleção 3D com 3 slots, criação com 8 classes/sexo independente, e diferenças da adaptação Server2 (DEV:1001 não migrar). Checkpoint documental, sem alterar gameplay.

## C41 — Selecao 4 livres + 3 VIP e criacao orientada pelas referencias
[C41 — frontend Slate real](docs/MISTLAND_C41_TELAS_PERSONAGENS.md): duas telas com 7 slots, categorias e controles de personalizacao; após login web local no desenvolvimento exibe preview da selecao sem fingir personagens/privilegios ou entrada no mundo. Cena 3D e backend autoritativo ainda pendentes.

## C42 — Login automático protegido no Windows
[C42 — sessão renovável após o loading](docs/MISTLAND_C42_AUTOLOGIN_WINDOWS.md): suporte ao site C05 (30 dias e rotation), armazenamento no Windows Credential Manager, checkbox Manter conectado, recuperar sessão após verificar atualização, trocar conta/logout. Inclui correção C41 fatal C1083. LoginServer/gameplay sem alteração.

## C42 FIX — Live Coding WinCred sem LNK2019
[C42 FIX — correção das referências ao WinCred](docs/MISTLAND_C42_AUTOLOGIN_WINDOWS.md): funções CredWriteW/CredReadW/CredDeleteW/CredFree resolvidas dinamicamente via Advapi32.dll, sem símbolos externos no linker de patches Live Coding. Exige Pull e reiniciar Editor para atualizar Build.cs.

## C43 — MetaHuman full body: aparencia versionada e morph bindings
[C43 — base de personalização de corpo e rosto](docs/MISTLAND_C43_METAHUMAN_CORPO_INTEIRO.md): componente C++ para malhas MetaHuman importadas com morph targets, materiais e presets; sem dependência do plugin experimental Collections. A arte/rig/UI 3D ainda exigem configurar os assets na Unreal.

## C44 — UI de personalização ligada ao MetaHuman full-body C43
[C44 — bindings UI -> perfil de aparência -> componente MetaHuman](docs/MISTLAND_C44_METAHUMAN_UI_INTEGRACAO.md): reutiliza o esquema C43, emite presets/controles com nomes estáveis e aplica somente a meshes/morphs existentes de ator 3D. Cena MetaHuman ainda depende de assets criados no Editor UE5.8; sem simular morph visual.

## C45 — MetaHuman pausado e personagem persistente de teste com Manny
[C45 — criar personagem real no banco e entrar com Manny no mundo local](docs/MISTLAND_C45_MANNY_PERSONAGEM_TESTE.md): lista/criação por sessão web, 4 slots grátis + 3 VIP backend, API em `htdocs`, SQL no `MistLand_Server`. MetaHuman C43/C44 preservado. Apenas desenvolvimento, sem falsa autorização do Dedicated WorldServer.

## C45 FIX — Corrigir acesso à criação após falha de DB
[Ver C45](docs/MISTLAND_C45_MANNY_PERSONAGEM_TESTE.md): slots grátis abrem formulário sem listagem, backend é autoridade da criação; botão recarregar; mensagens exatas para falhas de configuração SQL/MySQL. Mantém MetaHuman pausado e Manny.
