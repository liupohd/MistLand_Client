# MistLand — C31: tela real de carregamento da Unreal 5.8

**Objetivo:** integrar visualmente o boot C30 a uma transição de mapa de verdade, sem apresentar progresso inventado, iniciar login falso ou alterar o mundo atual.

## Implementação

- Mantido o `UMistLandGameInstance` criado em C30, sem GameMode/Character duplicado.
- `PreLoadMap` já identifica quando a Engine começa a carregar um nível. Agora configura `FLoadingScreenAttributes` do **MoviePlayer**, módulo próprio da Unreal Engine 5.8.
- Widget **Slate puro**, sem UObjects nem Tick de personagem, mostra fundo roxo escuro, título dourado MISTLAND, indicador de atividade e texto CARREGANDO MUNDO enquanto o carregamento real bloqueia o game thread.
- `bAutoCompleteWhenLoadingCompletes = true`, `bWaitForManualStop = false` e `MinimumLoadingScreenDisplayTime = -1`: não inventar porcentagem, não impor demora e encerrar automaticamente quando terminar a carga do mapa.
- Usa `IsRunningDedicatedServer()` e `IsMoviePlayerEnabled()` para evitar tela visual em servidor dedicado e ambientes sem MoviePlayer ativo. A interface de carregamento via MoviePlayer normalmente **não aparece no PIE padrão**; validar pelo **Standalone Game** ou build empacotada.
- Dependências privativas acrescentadas ao módulo: `MoviePlayer`, `Slate`, `SlateCore`. Nenhum plugin externo, arquivo `.uasset` ou mapa extra.

## Escopo real

Esta tela cobre **trocas de mapa** que passam pelo `PreLoadMap`, incluindo viagens posteriores. No **primeiro mapa do arranque do aplicativo**, o `UGameInstance` pode ser construído tarde demais para capturar toda a carga inicial; não afirmar que este bloco já implementa o splash inicial completo de um launcher. Também não representa autenticação, lista de personagens, instâncias prontas, porcentagem de download ou etapas do servidor.

## Como verificar no projeto principal

1. Fazer Pull da `main` e compilar `MistLand_Client` na Unreal 5.8.
2. Rodar em **Play > Standalone Game** ou build empacotada, pois o MoviePlayer não é mostrado normalmente no PIE convencional.
3. Após abrir `MistLand_World`, abrir o console e executar `open MistLand_World` para causar uma troca de mapa legítima. A tela MISTLAND / CARREGANDO MUNDO pode ser muito rápida no mapa pequeno; ela deve desaparecer quando o mapa terminar.
4. Conferir `Output Log`: `MistLand Boot: loading map ...` seguido de `MistLand Boot: map loaded ...`.
5. Em PIE normal, verificar que movimento, câmera, sprint, crouch, esquiva e lock-on continuam funcionando mesmo sem exibir a tela de MoviePlayer.
6. O dedicated server não deve mostrar interface nem perder seu `MistLandWorldGameMode` e seu heartbeat.

## Continuidade

O próximo passo para o Boot completo é separar front-end de mundo, sem trocar o `GameDefaultMap` por uma tela vazia ou deixar entrar no mundo com autenticação fictícia. Precisamos de um fluxo de login real antes de exigir autenticação ao abrir o mapa. A biblioteca GASP e as animações são independentes desta alteração.

**Sem compilação local no ambiente de publicação:** somente inspeção estática e publicação na `main`; confirmar o comportamento na máquina do desenvolvedor.

Referências Epic UE 5.8: `MoviePlayer.h`, `FLoadingScreenAttributes`, `IGameMoviePlayer::SetupLoadingScreen`.
