# MistLand — C32: frontend inicial nativo, sem login falso

**Base:** Boot C29-C31 portado da arquitetura inicial do Unity (GameRoot, startup.lua, main.lua, init_ctrl.lua, play.lua); agora o cliente abre uma entrada própria antes do mundo jogável.

## Acesso correto ao projeto

- No **cliente**, o mapa inicial agora é o **Entry do próprio Engine**: `EditorStartupMap=/Engine/Maps/Entry.Entry` e `GameDefaultMap=/Engine/Maps/Entry.Entry`. Não existe novo arquivo binário `.umap` gerado no Git; o map Entry é um recurso da Engine. Após Pull, fechar/reabrir o Editor para que use o novo Editor Startup Map; o Play no mapa já aberto continua executando o mapa aberto.
- O **Dedicated Server não foi redirecionado**: `ServerDefaultMap=/Game/Maps/MistLand_World.MistLand_World` e `GlobalDefaultServerGameMode=/Script/MistLand_Client.MistLandWorldGameMode`.
- A regra `GameModeMapPrefixes` atribui `MistLandFrontEndGameMode` exclusivamente aos mapas cujo nome começa com Entry. Este GameMode não cria Pawn Manny, HUD ou heartbeat de mundo; cria PlayerController padrão em modo UI e mostra o cursor.
- O C30 `MistLandGameInstance` segue único e persistente. No mapa Entry mostra uma interface Slate real, roxa/dourada, não colocada sobre um mundo carregado por trás. Ao entrar no mundo, remove a interface do viewport antes da viagem; `MistLandWorldGameMode` inicia o personagem e a gameplay normal.
- A UI do frontend mostra que **LoginServer ainda não está integrado**. Sem prompts de senha ou resultados falsos, sem criar contas fictícias.
- Em builds **não-Shipping**, o botão `ENTRAR NO MUNDO (DESENVOLVIMENTO)` usa `UGameplayStatics::OpenLevel` para abrir `MistLand_World` **apenas em NM_Standalone**. O botão é compilado fora em Shipping; Shipping não tem bypass de autenticação e fica bloqueado até o login real.
- `Config/DefaultGame.ini` passa a listar explicitamente `MistLand_World` em MapsToCook, pois a inclusão no código como texto de nome não garante seu cook em pacotes cliente quando o mapa inicial muda.
- C31 MoviePlayer continua disponível para uma transição real Entry -> MistLand_World em Standalone/build; não promete tela MoviePlayer no PIE.
- `MistLandPlayerController` e os controles da gameplay não foram alterados; ele já habilita `FInputModeGameOnly` em BeginPlay.

## Como usar

1. Pull `main`, fechar e reabrir o Unreal Editor 5.8 para o mapa Entry ser aberto. Se o editor continuar mostrando `MistLand_World`, abrir `/Engine/Maps/Entry` (ativar Show Engine Content no Content Browser); para testar o fluxo sempre usar Play a partir do Entry.
2. Compile/abra o Editor e pressione Play no Entry, ou inicie `Standalone Game` para que o GameDefaultMap seja respeitado. Deve aparecer **MISTLAND / O MUNDO AGUARDA** e a mensagem de que LoginServer ainda não está integrado.
3. Com um jogador, clique em **ENTRAR NO MUNDO (DESENVOLVIMENTO)**. O mapa de gameplay original deve abrir e manter câmera, controles, sprint, dodge, crouch e lock-on; este botão não autentica ninguém.
4. Para retornar ao frontend durante o desenvolvimento, comando do console `open Entry` ou reiniciar Standalone (com mapa default Entry). Play no mundo aberto continua entrando direto no mundo — comportamento normal do PIE.
5. Dedicated Server permanece abrindo MistLand_World, sem widgets; modo Shipping não mostra o botão de entrada de desenvolvimento.

## Escopo restante

A aparência é temporariamente feita em Slate por código, sem novos assets. Substituir Entry por um mapa dedicado de menu, criado e versionado no Unreal Editor, quando assets visuais estiverem prontos. Login e seleção reais requerem conectar protocolo do LoginServer e recuperação de personagens; sem isso, não há autenticação nem bloqueio remoto implementado no world server. O atalho de desenvolvimento não deve permanecer acessível em builds de produção.

**Validação:** foi realizada revisão estática do fonte e verificação do commit GitHub; a compilação do C32, o funcionamento do mapa Entry e o botão devem ser confirmados no Unreal 5.8 local.
