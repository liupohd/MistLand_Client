# MistLand — C10: Manny temporário (até MetaHuman)

**Objetivo:** usar um personagem visível e animado **sem recriar o sistema C++ de movimentação** nem tomar decisões permanentes de aparência. A identidade do protagonista e o futuro MetaHuman serão trabalhados com calma.

## O que foi implementado no código

- O próprio `AMistLandExplorerCharacter` carrega opcionalmente o `SKM_Manny_Simple` e o `ABP_Unarmed`, recursos oficiais da Unreal Third Person Template.
- A malha é posicionada como um personagem convencional da Unreal (altura `-89`, yaw `-90`). Ajustar se a versão do recurso diferir.
- As referências são **soft**: o C++ compila sem esses recursos no repositório e o projeto não precisa importar um novo GameMode nem um personagem jogável paralelo.
- A carga visual é ignorada em Dedicated Server.
- **Se um Blueprint/MetaHuman futuro já trouxer uma malha atribuída, esta rotina não a substitui.**
- A autoridade de movimento, sprint, esquiva e resistência permanece no código C08/C09.

## Passos no editor Unreal 5.8

1. **Fechar a Unreal**, sincronizar GitHub Desktop (branch `main`), abrir o projeto e compilar o C++.
2. No Editor, abrir **Ferramentas (Tools) → Adicionar Recurso ou Pacote de Conteúdo (Add Feature or Content Pack)**. Alternativa: **Gaveta de Conteúdo (Ctrl+Espaço) → Adicionar (+) → Adicionar Recurso ou Pacote de Conteúdo**.
3. Na aba **Blueprint**, escolher o pacote **Third Person / Terceira Pessoa** padrão e clicar **Adicionar ao projeto**. **Não criar outro projeto.** Esse pacote inclui os recursos do mannequin.
4. Na Gaveta de Conteúdo (Ctrl+Espaço), procurar:
   - `Content/Characters/Mannequins/Meshes/SKM_Manny_Simple`
   - `Content/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed`
   - Para packs mais antigos, o C++ preserva fallback para `SKM_Manny` e `Animations/ABP_Manny`.
5. **Não usar `BP_ThirdPersonCharacter` ou `BP_ThirdPersonGameMode` como classe de jogo.** Nosso `MistLandWorldGameMode` continua selecionado como GameMode padrão, e `MistLandExplorerCharacter` continua sendo o Pawn padrão.
6. Abrir `MistLand_World`, verificar `PlayerStart`, salvar e apertar Play. O personagem deve aparecer e usar animações básicas de idle/deslocamento/salto existentes no pacote. Sprint usa a animação de locomoção normal em velocidade maior; **ainda não existe animação dedicada de esquiva**.

Se o Manny não aparecer, conferir se o pacote adicionou os assets nos caminhos esperados e se o mapa não tem outro GameMode Override.

## Ajuste conforme os prints reais do projeto

Na Unreal 5.8 com o pacote Third Person importado, o modelo visível no Navegador de Conteúdo é `SKM_Manny_Simple`, e o Blueprint de animação fica dentro de `Anims/Unarmed/ABP_Unarmed`. O C10 original apontava para versões de nomes diferentes, impedindo o carregamento automático. Este ajuste não toca no GameMode, nas entradas de teclado nem nos sistemas de servidor.

## Observações

- **Atenção ao Git LFS:** `.uasset` está configurado para LFS e a cota já foi excedida anteriormente. Os assets do Third Person poderão funcionar localmente, mas o seu push poderá ser bloqueado. Não tentar contornar o limite enviando arquivos `.uasset` maiores de 100 MB como Git normal. Resolver a estratégia de armazenamento antes de publicar os recursos.
- O commit C10 só inclui arquivos texto C++ e documentação, não assets binários do Manny.
- Dependências de animação do `ABP_Unarmed` vêm do pacote; a primeira abertura pode compilar shaders e animações.
- Visual temporário não define a direção artística final. Quando chegar a hora, um personagem próprio/MetaHuman será atribuído à malha do mesmo personagem nativo, com animações retarget e ajustes separados de desempenho para mobile.
- **Este checkpoint não implementa criação de personagem, MetaHuman, animação de esquiva, escalada ou planador.** Tudo isso será feito em fases futuras.
- **A compilação C10 e a aparência do Manny ainda precisam ser verificadas no PC do desenvolvedor.**

Veja [visão do jogo](MISTLAND_VISAO_E_DIRETRIZES.md) e [movimentação C09](MISTLAND_C09_MOVIMENTO.md).
