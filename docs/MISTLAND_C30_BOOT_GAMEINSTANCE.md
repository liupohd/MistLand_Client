# MistLand — C30: primeiro porte nativo do Boot

**Origem:** código do Unity em `Assets/Game/Scripts/Boot/GameRoot.cs` e `ManHeStartGame.cs`, `Assets/Game/Lua/startup.lua`, `main.lua`, `init/init_ctrl.lua` e `play.lua`. Auditoria detalhada no [C29](MISTLAND_C29_BOOT_ORIGINAL.md).

## O que foi implementado agora

- `UMistLandGameInstance` é o único ponto persistente de inicialização do **cliente Unreal**, sem reexecutar o `GameRoot.cs` ou Lua do Unity.
- `Config/DefaultEngine.ini` passa a usar `GameInstanceClass=/Script/MistLand_Client.MistLandGameInstance`.
- `Init` registra callbacks de carregamento de mapa da própria Unreal (`PreLoadMap` e `PostLoadMapWithWorld`); `OnStart` identifica mapa que já estava aberto; `Shutdown` remove os callbacks.
- `EMistLandBootPhase` expõe `Starting`, `LoadingMap`, `MapLoaded` e `ShuttingDown`. O evento `OnBootPhaseChanged` informa o estado para futura UI UMG. O GameInstance também expõe o mapa carregado e o mapa pendente.
- A verificação de `LoadedWorld->GetGameInstance() == this` evita que uma janela de Play in Editor marque como seu um mapa de outra instância. Os eventos são liberados no encerramento para não manter callbacks obsoletos.
- O mapa atual `MistLand_World` continua como `EditorStartupMap`, `GameDefaultMap` e `ServerDefaultMap`; `MistLandWorldGameMode`, `MistLandExplorerCharacter`, câmera, esquiva, crouch e seus assets não foram modificados.

## Sem falsas promessas

- **`MapLoaded` significa apenas que a Unreal concluiu o carregamento do nível**; não representa login, inventário, personagem selecionado, sessão autenticada nem instância autorizada. A criação desses estados aguarda implementação real.
- Nenhum widget, tela de carregamento visual, login, seleção de personagem, atualizador, protocolo de rede ou fluxo de autenticação foi criado neste bloco.
- O Dedicated Server também instancia a classe por padrão, mas **não cria HUD e não interfere no GameMode nem no heartbeat C25**.
- O `PreLoadMap` é global: em um PIE com vários mundos, outras GameInstances podem observar o evento de começo. O `PostLoadMapWithWorld` confirma apenas o mundo pertencente a esta GameInstance. Não usar a fase `LoadingMap` como autorização nem para controle de jogadores.
- A auditoria C29 não identificou conclusivamente a classe vinculada à cena inicial do Unity. Portamos a responsabilidade comum de persistência, não o código duplicado de ambos.

## Testar na máquina principal

1. Pull da `main` e compilar o cliente na Unreal 5.8.
2. Abrir `MistLand_World` e Play. Deve aparecer no Output Log `MistLand Boot: GameInstance initialized` e `MistLand Boot: map loaded: ...`.
3. Caminhar, pular, agachar, esquivar e usar lock-on para confirmar ausência de regressões.
4. Rodar PIE com dois jogadores: cada GameInstance só deve registrar como carregado seu mundo. Fechar PIE e reabrir confirma limpeza dos delegates.
5. Compilar `MistLand_ClientServer` caso esteja trabalhando com Dedicated Server; nenhum widget foi adicionado.

## Próximo bloco

Adicionar **frontend real** (loading/login/seleção) com um mapa e UI próprios, conectando estados do GameInstance aos resultados reais do backend. Só trocar o `GameDefaultMap` quando houver frontend utilizável, mantendo um caminho de entrada no `MistLand_World` para desenvolvimento. Não criar telas que autorizem um login sem servidor nem alterar o GASP/QingGong.
