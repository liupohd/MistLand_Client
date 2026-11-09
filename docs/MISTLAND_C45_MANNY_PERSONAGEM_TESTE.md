# MistLand — C45: MetaHuman pausado, personagem real de teste e Manny

## Checkpoint preservado

MetaHuman do corpo inteiro, presets faciais e corporais, C43/C44, layouts e contratos de aparência **ficam preservados no repositório**, mas sem novas alterações de assets ou personalização até voltarmos ao projeto visual. A UI completa `BuildCreation()` permanece no código; enquanto isso `BuildTestCreation()` oferece somente nome, classe e corpo, para voltar ao gameplay. O jogo continua usando `AMistLandExplorerCharacter` com o mesh provisório `SKM_Manny_Simple` e os movimentos/animações anteriores. Nenhum arquivo de gameplay foi editado.

## Fluxo temporário de desenvolvimento (real no MySQL)

1. Loading de atualizações e login no site; auto login C42 continua intacto.
2. Após autenticação web, o cliente Unreal em desenvolvimento abre a seleção C45 e chama `POST /api/mistland/character.php?action=list` com `session_token` no corpo JSON.
3. O site valida o token em `mistland_auth`, obtém o `account_id` da sessão, conecta a **segunda base** `mistland` e retorna personagens reais do titular.
4. Lista vazia: abre criação temporária (nome, classe 0..4 e corpo 0..1, sem MetaHuman). O botão envia `action=create` com o slot selecionado. O banco cria `role_id` estável, nível 1 e `appearance_json=NULL`.
5. Após HTTP 201 verdadeiro, o cliente busca a lista outra vez e exibe o personagem criado; slots 0..3 gratuitos e 4..6 VIP conforme os direitos vindos do banco do jogo (por padrão nenhum VIP).
6. Selecionar um `role_id` efetivamente presente na lista liberada habilita **ENTRAR COM MANNY (DESENVOLVIMENTO)**. O botão inicia o fluxo local existente para `MistLand_World`, sem mudar pawn, GameMode, habilidades ou animações.
7. **Limitação importante:** esse world travel ainda é `NM_Standalone`, está excluído em `Shipping` e **não é autenticação/admissão do Dedicated WorldServer**. O código não passa token web para o servidor do mundo. A identificação persistente do personagem existe no banco para vincular inventário/progressão nos próximos blocos.

## Banco / PHP

- **Servidor:** `MistLand_Server/sql/migrations/002_characters.sql` cria as tabelas em `mistland`, **não** em `mistland_auth`.
- **Site:** `htdocs/api/mistland/character.php` valida sessão na base de contas e consulta/cria na base de jogo.
- **Arquivo local Git-ignorado:** `htdocs/api/mistland/characters.local.php` deve ser copiado de `characters.local.example.php` com usuário e senha de acesso restrito a `mistland`.
- **Unreal:** `Config/DefaultGame.ini` recebe `[MistLandCharacters] CharacterApiUrl=http://127.0.0.1/api/mistland/character.php`. Não grava nem expõe credenciais.
- Nenhum SQL é executado automaticamente pelo GitHub. Se o banco ou a configuração faltar, a interface mostra erro em vez de inventar um personagem.

## Para executar na máquina

1. GitHub Desktop: Pull `MistLand_Server`, `htdocs`, `MistLand_Client` nas suas `main`; não é necessário criar branch.
2. phpMyAdmin/XAMPP: no MySQL, importar **somente** `MistLand_Server/sql/migrations/002_characters.sql`. Confirme que o banco `mistland` agora tem `mistland_character` e `mistland_character_slots`. As tabelas de `mistland_auth` permanecem intactas.
3. Copiar `htdocs/api/mistland/characters.local.example.php` para `characters.local.php`; configurar DSN `dbname=mistland`, usuário e senha MySQL válidos e com permissões neste banco.
4. Subir Apache e MySQL; **fechar Unreal Editor completamente** depois do Pull, abrir o projeto UE5.8 e compilar (incluindo C++ e UHT) antes do teste.
5. Abrir `Entry`, deixar a verificação de updates completar, fazer login/auto login. A UI consulta a lista; no primeiro acesso apresenta criação. Criar um nome alfanumérico de 3–24 caracteres e clicar **CRIAR NO BANCO DO JOGO**.
6. A seleção mostra o personagem real com nome/classe/nível; clicar nele e depois **ENTRAR COM MANNY (DESENVOLVIMENTO)**. O mundo abre com `AMistLandExplorerCharacter` e Manny, sem setup adicional do MetaHuman.
7. Se aparecer erro 503, conferir `characters.local.php`, a importação SQL e se Apache/MySQL estão ativos. Se 401, sessão web expirou — voltar ao login. Se 409, nome ou slot já existe.

## Próximos sistemas

- Associar `role_id` ao inventário/equipamentos/progressão persistentes do servidor e carregar dados na entrada do personagem; sem pular autenticação, sem cache fake.
- Substituir o atalho de mundo de desenvolvimento por autorização emitida pelo `LoginServer` e verificada no Gateway/WorldServer antes de release.
- Depois de concluir os sistemas gameplay, retomar MetaHuman C43/C44, mapear morphs reais e cenário 3D, reconstruindo aparência sobre o mesmo `role_id`.

**Status:** arquivos publicados na main, verificação estática e GitHub; SQL/XAMPP e compilação Unreal locais não executados nesta sessão.

## C45 FIX — Criação disponível mesmo se a lista apresentar 503

A captura da seleção mostrou quatro slots gratuitos desativados e mensagem de banco indisponível. O problema era duplo: ausência/erro de configuração do banco de gameplay (a mensagem 503 não prova qual) e uma restrição da UI que **desativava todos os quatro slots** caso a listagem falhasse.

Correções:
- Os **4 slots gratuitos sempre abrem o formulário**, mesmo após falha de listagem; eles mostram que o banco ainda não foi consultado. Os **3 VIP permanecem bloqueados** enquanto o servidor não confirmar o direito.
- Botão `RECARREGAR PERSONAGENS` na seleção, sem precisar sair da conta nem reiniciar o jogo.
- O botão de criação permite tentar uma operação real mesmo sem listagem anterior; o PHP valida a sessão e o MySQL garante `UNIQUE(account_id,slot_index)`, nome único e travamento de slots VIP. A UI só confirma sucesso após HTTP 201, e recarrega a lista real.
- Mensagens específicas para `character_migration_required`, `game_database_not_configured`, `game_database_wrong_schema`, `game_database_connection_failed`, além dos problemas com o DB de login.
- Sem personagens falsos, sem seeds mágicas, sem acesso ao WorldServer, sem mexer em MetaHuman e Manny.

**Necessário no PC:** fazer Pull de `htdocs` (C06 FIX) e do cliente; verificar as tabelas em `mistland` e `characters.local.php`. A publicação do PHP no Git não instala nem configura o MySQL local. Fechar/reabrir UE5.8 e compilar. Se continuar 503, o novo texto indica a causa provável.

## C46 — Entrada de personagem persistente no mundo local Manny

A seleção mostrou `Test1` nível 1 Guerreiro, confirmando criação e listagem de personagens no banco. O botão `ENTRAR COM MANNY (DESENVOLVIMENTO)` precisava concluir uma viagem local ao mapa do mundo.

- `EnterSelectedTestWorld` exige o `role_id` presente na lista real, token web ativo, world `Entry` e `NM_Standalone`. Agora mostra feedback na própria tela em caso de modo incorreto, em vez de retornar silenciosamente.
- Após clicar, informa `Entrando no MistLand_World com Manny...` e agenda a mudança de mapa com `SetTimerForNextTick`. Não remove a UI Slate ou descarrega o mapa enquanto o callback do botão ainda está executando.
- `EnterWorldForDevelopment` revalida os mesmos requisitos e chama `OpenLevel` com **`/Game/Maps/MistLand_World`**, caminho completo usado pelo projeto, em vez de somente `MistLand_World`.
- Previne clique duplicado com `bDevelopmentTravelQueued`, limpa esse estado no logout e shutdown e escreve logs de tentativa/cancelamento/chegada sem exibir token.
- **Somente build não-Shipping**, offline/Standalone; não concede admissão ao Dedicated WorldServer. Manny, mapa, gameplay, login, inventário, MySQL e MetaHuman pausado permanecem sem alteração.

Para conferir: Pull, reiniciar Unreal Editor, compilar, dar Play no `Entry`, selecionar Test1 e clicar **ENTRAR COM MANNY (DESENVOLVIMENTO)**. Deve abrir `MistLand_World`, onde o GameMode atual spawna `AMistLandExplorerCharacter` (Manny), com `AMistLandPlayerController`. Se não abrir, consultar `Output Log` por `MistLand Characters` e `LogLoad`. Execução local e compilação ainda não verificadas pelo GitHub.
