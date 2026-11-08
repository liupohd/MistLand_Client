# MistLand — C29: rastreamento do Boot do cliente Unity original

**Escopo: auditoria direta de arquivos originais no Google Drive e da árvore da Unreal na main.** Sem novos scripts de inicialização, mapas, UI, branch, testes ou assets no cliente. Infraestrutura do servidor continua fora do foco atual.

## Origem descoberta

- Local do Boot legado: `u3d_xmad/Assets/Game/Scripts/Boot`. Pasta Drive: https://drive.google.com/drive/folders/14UbRfApyOfRdlV-Rtr4LnMpAnKjfKrZt
- `GameRoot.cs`: entidade de boot com `Awake`, `Start`, `StartGame`, `Restart`, `Update` e hooks de pausa/foco. Garante loading persistente, inicializa logging e integra Lua (`LuaState`, `LuaBundleLoader`, `LuaLooper`).
- `ManHeStartGame.cs`: implementação alternativa de entrada com responsabilidades equivalentes. **Ainda não foi demonstrado por referência de cena/prefab qual das duas classes está ativa no build principal**; não portar ambas como serviços paralelos.
- `UnzipAssetBundle.cs`, `UnzipAssetBundleView.cs`, `ZipUtils.cs`: extração/preparação de pacotes no cenário original. `SDKManager.cs` e `SDKFuncWraper.cs` integram antigas plataformas de distribuição. Não são equivalentes automáticos do mecanismo de pak/IoStore ou do login do MistLand.
- `u3d_xmad/Assets/Game/Lua/startup.lua`: configura carregamento/cache/manifests e faz `require "main"`.
- `Lua/main.lua`: define `GameStart`, `GameUpdate`, `GameStop`, `GameFocus`, `GamePause` e atualiza os controladores. Chama `require("init/init_ctrl")` e `PushCtrl(...)` no `GameStart`.
- `Lua/init/init_ctrl.lua`: mostra loading, carrega configurações, fluxo de inicialização e atualizações, faz preload de `play.lua` e seus módulos, aguarda assets de login e chama `LoginCtrl.Instance:StartLogin(...)`.
- `Lua/init/init_require.lua`: carrega `game/common/require_list` gradualmente, 24 entradas por atualização. `Lua/init/init_download.lua` controla manifests e downloads remotos quando configurados.
- `Lua/play.lua`: cria Runner, EventSystem, TimerQuest, CountDown, GameNet, ConfigManager, GameMapHelper, PreloadManager, EffectManager, UserDefalut e ModulesController. Isso é inicialização de **módulos do jogo**, não o ponto de boot original mais baixo.

## Sequência realmente verificada no código

```text
Scene/Prefab de entrada Unity
  -> (GameRoot.cs ou ManHeStartGame.cs, verificar qual está na cena ativa)
  -> Awake: Loading persistente, logging e ciclo de vida
  -> Start/StartGame: LuaState + LuaBundleLoader
  -> luaState.DoFile("startup.lua")
  -> startup.lua: ResUtil / ResMgr / BundleCache / manifests
  -> require "main"
  -> main.lua: GameStart() -> PushCtrl(init/init_ctrl)
  -> GameUpdate() a cada frame
  -> InitCtrl: config, loading, init, preloads
  -> init_require.lua / init_download.lua conforme estados e flags
  -> play.lua: inicializa os módulos
  -> LoginCtrl.Instance:StartLogin(...)
  -> login / lista de personagens / seleção / mundo
```

O último trecho 'login / lista / seleção / mundo' representa o fluxo funcional do MMORPG e deve ser rastreado separadamente até a cena; `init_ctrl.lua` comprova especificamente a chamada ao StartLogin e o carregamento da cena de login `W3_TS_DengLu_Main`, não a implementação completa de login/seleção/mundo na Unreal.

## Estado real do cliente Unreal em C28

- `Config/DefaultEngine.ini`: `GameInstanceClass=/Script/Engine.GameInstance`, `GameDefaultMap`, `ServerDefaultMap` e `EditorStartupMap` todos direcionados a `MistLand_World`; `GlobalDefaultGameMode` é `MistLandWorldGameMode`.
- Fonte C++ versionada: `MistLandWorldGameMode`, `MistLandExplorerCharacter`, `MistLandPlayerController` e `MistLandLocomotionAnimInstance`. **Não há GameInstance/boot/login/select-role equivalente** na árvore pública C28.
- `MistLand_World.umap` é o único mapa de jogo binário versionado. Outros assets locais podem existir no editor do desenvolvedor e não devem ser apagados. O fluxo de animação GASP C27/C28 continua independente.

## Portar do jeito certo sem refazer a gameplay

1. Primeiro confirmar qual prefab/cena inicial do Unity referencia `GameRoot.cs` versus `ManHeStartGame.cs` (usando o GUID em `.meta` e a cena/prefab). As classes cumprem funções similares; a Unreal deve ter **um único boot nativo**.
2. Na Unreal, `UGameInstance` próprio deve ser o coordenador persistente de estados (inicializando, patch/versão se aprovado, login, seleção, entrando no mundo, mundo ativo). **GameMode do mundo não é substituto para o boot do cliente** e Dedicated Server não deve criar UI.
3. Reimplementar UI de carregamento/login/seleção em UMG com assets próprios e fluxo real. Manter gameplay do `MistLandExplorerCharacter` no `MistLand_World` até o handoff final. Não criar telas que finjam autenticação ou conectividade.
4. A configuração/atualização de assets Unity via AssetBundles e downloads não deve ser copiada literalmente. Definir política Unreal de cook, IoStore/pak e patch antes de migrar o atualizador.
5. Integrar servidor C++ próprio quando o bloco de login/seleção for retomado; por enquanto a infraestrutura está pausada por decisão do desenvolvedor.
6. Preservar `C18` esquiva aprovada, `C20` câmera/zoom, `C27` crouch e a biblioteca GASP em projeto de origem. Nada de segundo Pawn/GameMode ou estrutura paralela de testes.

## Não portar

- Endereços e endpoints antigos hardcoded em `Lua/main.lua`, SDKs de terceiros ou login de distribuição, cookies/tokens históricos, monetização, GameRoot e ManHeStartGame simultaneamente.
- Lua/Unity MonoBehaviour, AssetBundle ou cena `W3_TS_DengLu_Main` como se fossem executáveis diretamente na Unreal; só comportamento e organização do fluxo servem como referência.

## Próximo trabalho

Verificar a cena/prefab ativo do legado para decidir a variante de Boot. Em seguida, quando autorizado a implementar o boot, trabalhar diretamente na `main` do MistLand_Client com `UGameInstance` persistente e UI real, sem afetar o mundo atual nem a build dedicada.

## Fontes

- [Boot Unity original](https://drive.google.com/drive/folders/14UbRfApyOfRdlV-Rtr4LnMpAnKjfKrZt)
- [Pasta Lua original](https://drive.google.com/drive/folders/1bYbfu14jP0paePwcCe9LY3Y8wzUbB_NU)
- [Cliente Unreal atual](https://github.com/liupohd/MistLand_Client)
- [Checkpoint GASP C28](MISTLAND_C28_CHECKPOINT_GASP_QINGGONG.md)
