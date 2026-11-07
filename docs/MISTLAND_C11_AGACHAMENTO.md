# MistLand — C11 • Agachamento nativo e base para deslize

## Entregue neste checkpoint

- `AMistLandExplorerCharacter`: agachamento **nativo de `ACharacter::Crouch/UnCrouch`**. `UCharacterMovementComponent` permite agachar, reduz altura da cápsula de 90 cm para 56 cm e limita velocidade agachado a 240 cm/s.
- `ToggleCrouch()` é `BlueprintCallable`: serve tanto ao Enhanced Input quanto a um botão de interface mobile no futuro. Não adicionamos componente de movimento paralelo, RPC manual nem duplicação da lógica de crouch. O agachamento usa flags do movimento nativo para replicação/predição.
- **Teclas:** `Ctrl esquerdo` ou `C` alternam agachar/levantar. Clique do analógico direito no controle também alterna.
- **Câmera:** desloca o enquadramento vertical suavemente enquanto agachado. A prévia de FOV de corrida não ocorre no agachamento.
- **Interações:** sprint e esquiva não ativam enquanto agachado. Na hora de levantar, a Unreal verifica se há espaço livre sobre o personagem (por exemplo, um teto baixo). Agachar exige contato com o chão.
- **Deslize:** ainda NÃO implementado. A intenção é no futuro diferenciar `Ctrl` + sprint/velocidade alta (slide) de `Ctrl` em velocidade normal (crouch), respeitando geometria, stamina, cooldown e servidor.

## C12: Integração visual do agachamento (preparação de C++ e roteiro local)

**Status:** código de leitura de estado publicado; a animação visual **ainda exige integração local de assets .uasset no editor**. Não apresentar esta etapa como animação final já concluída.

### Fonte das animações

O pacote padrão de Third Person na UE5.8 fornece `ABP_Unarmed` para idle/caminhada/corrida/salto, **mas não contém clipes de agachamento prontos** no template base. Uma fonte gratuita identificada e verificável é:

- [MoCap Online Free Animation Pack — Fab](https://www.fab.com/listings/64c53af0-dcb7-4483-9d65-5cbc84bd9a93): `Crouch_Idle_V2` e `CrouchWalk_F`, ambos da lista oficial de recursos oferecidos pelo pacote. A própria página informa que a transferência ao esqueleto UE5 Manny requer IK Retargeter/retarget adequado; não presumir compatibilidade direta.

Não iniciar compra, download ou importação de assets na conta do desenvolvedor sem ele realizar os passos no Fab/Unreal.

### Pacote instalado e nomes confirmados em capturas da Unreal (07/11/2026)

O desenvolvedor conseguiu adicionar o conteúdo **`MCO_Mocap_Basics`** diretamente no projeto. A pasta **`Content/MCO_Mocap_Basics/Animation/Mobility_Pro/In_Place`** contém as sequências de animação abaixo, vistas nos prints:

- **`MOB1_Crouch_Idle_V2_IPC`** — agachado parado.
- **`MOB1_CrouchWalk_F_IPC`** — caminhada para frente agachado.

A pasta irmã **`Root_Motion`** possui versões `MOB1_Crouch_Idle_V2` e `MOB1_CrouchWalk_F`. **Preferir as versões In_Place para nosso CharacterMovement**, pois a velocidade/deslocamento já são controlados por C++ e pelo servidor. Outras animações observadas: `MOB1_Jog_F_IPC`, `MOB1_Run_F_IPC`, `MOB1_Walk_F_IPC` e sequências `Stand_Relaxed`, além de pastas `Scared`, `Walks` e `Conversations`. Elas não são integradas ao gameplay neste checkpoint.

**Ponto de compatibilidade ainda não confirmado na Unreal local:** as capturas não mostram qual Skeleton está associado às sequências. O fornecedor documenta o Mobility pack original com esqueleto do mannequin UE4; o alvo é `SKM_Manny_Simple` do UE5. **Não plugar diretamente no `ABP_Unarmed` sem conferir compatibilidade.**

#### Retarget na Unreal Engine 5.8 (fluxo Auto Retarget, sem criar outro personagem)

1. Selecione **ambas** `MOB1_Crouch_Idle_V2_IPC` e `MOB1_CrouchWalk_F_IPC` na pasta `Mobility_Pro/In_Place` (`Ctrl` + clique).
2. Botão direito → **Retarget Animation Assets / Redirecionar ativos de animação**. Na janela, confira **Source Preview Mesh** com o mesh/skeleton do MoCap; em **Target Preview Mesh**, escolha **`SKM_Manny_Simple`**.
3. Com **Auto Generate Retargeter** ligado, pré-visualize idle/caminhada. O alvo deve realmente dobrar os joelhos, mantendo pés e quadril em altura consistente. Se a pose estiver incorreta, corrigir no IK Retargeter em vez de exportar às cegas.
4. **Export Animations** → destino local sugerido `/Game/MistLand/Animations/Crouch`. Salvar as duas novas sequências com nomes distintos `A_MistLand_CrouchIdle`, `A_MistLand_CrouchWalk` (renomeie pelo Content Browser se o diálogo não oferecer essa forma exata).
5. Só depois criar o `Blend Space 1D` no skeleton do Manny e conectar as transições ao `ABP_Unarmed` conforme roteiro abaixo.

Documentação oficial: https://dev.epicgames.com/documentation/unreal-engine/auto-retargeting-in-unreal-engine. Não adicionar assets `.uasset` ao Git enquanto a cota Git LFS estiver esgotada.

### Exposição nativa ao Anim Blueprint

- `AMistLandExplorerCharacter::IsCrouchingForAnimation()` consulta diretamente `ACharacter::bIsCrouched`. Este é o mesmo estado da cápsula/predição/replicação, **não uma nova propriedade**.
- `AMistLandExplorerCharacter::GetHorizontalSpeedForAnimation()` devolve `GetVelocity().Size2D()` em cm/s para controlar a transição entre crouch idle e crouch walk.
- Continuam valendo as teclas `Ctrl`/`C` e a movimentação agachada do C11. A IA de stealth e o slide **não** foram implementados.

### Integração no editor Unreal 5.8 (passo a passo confiável)

1. **Fechar o editor, fazer Pull do último C12, compilar o C++ e abrir a Unreal.**
2. No navegador de conteúdo, conferir `Characters/Mannequins/Anims/Unarmed/ABP_Unarmed`. Ele já é usado pelo personagem C++: não altere GameMode nem troque Pawn.
3. No Fab, adicionar o pacote gratuito à biblioteca e importar para **este** projeto. Localizar `Crouch_Idle_V2` e `CrouchWalk_F`. Verificar o Skeleton das duas sequências.
4. **Se o Skeleton não for o Manny (`SK_Mannequin` do pack atual), primeiro executar IK Retargeting** para o esqueleto da malha `SKM_Manny_Simple` e conferir as poses prévias. Não usar sequências do skeleton errado no ABP.
5. Com clipes compatíveis, criar um `Blend Space 1D` para o esqueleto Manny em uma pasta de animações local do MistLand, por exemplo `Content/MistLand/Animations/BS_Crouch`. Definir eixo `Speed` de `0` a `240` cm/s, idle em `0`, crouch walk em `240`. Salvar.
6. Abrir **`ABP_Unarmed`** (ou duplicar apenas o asset de animação para futura personalização, mantendo a classe de personagem C++). No `Event Graph`, usar `Try Get Pawn Owner → Cast To MistLandExplorerCharacter` para ler `IsCrouchingForAnimation` e `GetHorizontalSpeedForAnimation` e armazenar em variáveis do AnimBP `bMistLandCrouching` e `MistLandHorizontalSpeed`. Usar `IsValid` no dono para evitar erros na prévia.
7. No `AnimGraph`, localizar a pose final da locomoção. **Inserir um `Blend Poses by Bool` ANTES de `Output Pose`:** entrada `False` recebe a pose original do ABP; entrada `True` recebe um `Blendspace Player` do `BS_Crouch`, alimentado por `MistLandHorizontalSpeed`. `Active Value` recebe `bMistLandCrouching`. Usar transição de aproximadamente `0,18 s` inicial para evitar corte brusco. Salvar e compilar o ABP.
8. Testar no `MistLand_World`: `C` parado → joelhos dobrados; `WASD` agachado → animação de marcha; `C` para levantar → pose normal. Testar `Shift` e `Alt` agachado. **Se o manequim ficar no ar ou atravessar chão, revisar retarget/offset da malha, não alterar fisicamente a cápsula para esconder problema visual.**
9. Testar com 2 jogadores em PIE: estado de agachamento replicado e pose do outro jogador visível. Essa validação será necessária antes do deslize e stealth.

### Cuidados com o Git/LFS

- `ABP_Unarmed`, Blend Spaces e animações são `.uasset`. A cota atual de Git LFS do repo está esgotada. Preservar localmente e **não dar Push** desses binários até definir armazenamento/versionamento. Não fazer `git reset --hard` nem apagar `Content/Characters`.
- O commit de preparação contém **apenas código e documentos**, sem importar ou alterar `.uasset` no GitHub.

### Critérios de aceite para a etapa visual

- O Manny altera postura de fato, **não apenas a câmera**; animações agachado parado e andando corretas, transições suaves para ficar de pé.
- A física da cápsula, teto baixo, sprint/esquiva bloqueados e replicação continuam corretos.
- O futuro MetaHuman reutiliza os mesmos dados de animação por retarget, sem recriação da lógica de gameplay.

## Resultado observado em 07/11/2026 — pendência visual CONFIRMADA

O desenvolvedor testou `MistLand_World` na Unreal 5.8 com `SKM_Manny_Simple` e `ABP_Unarmed` carregados: ao apertar `C` ou `Ctrl`, **a câmera desce, mas o boneco permanece com postura ereta** (evidência: captura de tela do PIE enviada na conversa). A causa mais provável é que o `ABP_Unarmed` ainda não possui transição para animações agachadas. **Não afirmar que a cápsula reduziu e a velocidade mudou sem verificar no editor**; esses comportamentos estão configurados no C++ mas não foram confirmados por essa imagem.

**Critério de conclusão do agachamento visual, antes do slide/stealth:**

1. Inspecionar `Content/Characters/Mannequins/Anims/Unarmed` no editor para identificar o `ABP_Unarmed` e as sequências disponíveis; não presumir que existam `Crouch Idle` e `Crouch Walk`. Usar animações compatíveis com o esqueleto do Manny, por retarget se necessário.
2. No `ABP_Unarmed`, ler a propriedade nativa `IsCrouched` do `AMistLandExplorerCharacter`/CharacterMovement. Criar estados ou blend da postura agachada (parado e deslocando), com transições ao levantar. **Não criar outro personagem C++ nem novo agachamento duplicado.**
3. Ajustar animações para que pés e quadril acompanhem a cápsula e a câmera; **não achatar/escalar o mesh** para simular joelhos dobrados.
4. Validar no PIE: `C` abaixa o corpo e câmera; `WASD` executa caminhada agachada; `C` levanta; teto baixo impede levantar; `Shift` e `Alt` não executam sprint/esquiva agachado. Verificar estado de cápsula e `MaxWalkSpeedCrouched=240` em Detalhes/depuração.
5. Validar também em PIE com dois jogadores para confirmar postura replicada antes de evoluir para stealth.
6. **Distribuição:** animações e `ABP_Unarmed` alterados são arquivos `.uasset`, bloqueados atualmente pela cota Git LFS. Não apagá-los localmente nem forçar push de binários; definir armazenamento/versionamento antes da entrega em outras máquinas.

**Próximo checkpoint funcional:** animações reais de agachar (idle/caminhada/levantar) e validação da cápsula. **Depois** virão slide, ruído e percepção de inimigos.


## Limite visual importante

O **`ABP_Unarmed` do Third Person** que está instalado pode não ter estados/clipes de agachar. A física/cápsula e câmera funcionam, mas **não há garantia de que Manny flexione os joelhos corretamente** antes de integrarmos animações `Crouch Idle`, `Crouch Walk` e transições no Anim Blueprint. Não comprimir/achatar a malha com `SetRelativeScale3D` como solução falsa. Quando houver animações compatíveis, reutilizar `IsCrouched()` da classe existente; não adicionar outro estado de agachamento.

## Passo a passo no PC

1. Salvar e fechar a Unreal; no GitHub Desktop sincronizar o `main`. **Não enviar os `.uasset` importados do Third Person, porque a cota Git LFS está esgotada.**
2. Compilar `MistLand_ClientEditor Win64 Development` com editor fechado. Se houver erro, enviar o log completo.
3. Abrir `MistLand_World` e apertar `Play`.
4. `Ctrl` ou `C` para agachar/levantar; `WASD` para movimentar lentamente agachado. Testar `Shift` agachado (não deve acelerar), `Alt` agachado (não deve esquivar) e a câmera suave.
5. Se experimentar entrada de teto baixo, usar um objeto temporário no editor local, sem adicionar assets ao git, e verificar que o personagem não consegue levantar através do teto.
6. Na fase de animação, integrar crouch clips no `ABP_Unarmed`/sua futura instância de animação, preservando o código de movimento.

## Atenções

- O binário não foi compilado neste ambiente. Compilação e visual em UE 5.8 devem ser confirmados no computador do desenvolvedor.
- O sistema de slide futuro precisará de movimento autoritativo e predição dedicada (ou das capacidades nativas do CharacterMovement) antes de testes com latência. Não presumir que o crouch existente seja um slide.
- Os demais sistemas do C08–C10, Manny temporário e plano posterior de MetaHuman permanecem inalterados.
