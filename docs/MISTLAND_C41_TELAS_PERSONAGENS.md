# MistLand — C41: telas de seleção e criação com as referências visuais

## Referências aprovadas (fornecidas pelo usuário)

1. **Criação:** cenário oriental com templo, cachoeiras, cerejeiras, iluminação noturna; personagem 3D corpo inteiro no centro; painel esquerdo de classes e sexo; painel direito com categorias de personalização, presets, tons de pele e controles de detalhe; entrada de nome e botão Criar Personagem.
2. **Seleção:** mesmo cenário e avatar no centro; lista de personagens à esquerda, detalhes à direita; botão Entrar no Mundo, Criar Novo e slots VIP.
3. **Regra decidida pelo usuário:** **4 slots normais mais 3 slots VIP** (total **7**, diferentemente da contagem ilustrativa de espaços na imagem). Sem supor preços, títulos VIP ou desbloqueios automáticos.

## Implementação C41 no projeto real

- Componente nativo Slate novo `SMistLandCharacterFrontEnd.h/.cpp`, com duas páginas alternáveis: **Seleção** e **Criação**. Não é mockup de imagem nem projeto separado.
- Tela de seleção exibe **7 posições**: 0..3 são as quatro posições de conta; 4..6 exibem bloqueio VIP. As quatro posições gratuitas mostram que a lista real ainda depende do servidor, sem personagens inventados, nomes fictícios ou níveis fabricados. O botão de entrar no mundo permanece desativado.
- Apenas no desenvolvimento não-Shipping, após login web C39 bem-sucedido, o `UMistLandGameInstance` abre **a prévia da seleção**, com botão para **personalizar em prévia**. O acesso no mundo por login web **não é liberado**; a conta autenticada no site ainda não foi verificada pelo `MistLand_LoginServer`.
- Tela de criação contém as cinco classes citadas na referência (Guerreiro, Mago, Arqueiro, Monge, Assassino), sexo/corpo masculino e feminino **independentes da classe**, oito categorias (Rosto, Cabelo, Olhos, Sobrancelhas, Marcas, Corpo, Trajes e Acessórios), presets, paletas de cor, nome de personagem e sliders por parâmetro. Seleções e sliders modificam o estado do editor no widget.
- Clicar `CRIAR PERSONAGEM` **não grava dados fictícios nem finge sucesso**; exibe aviso de que a persistência/autorização está pendente. O seletor mostra 4+3 visualmente, mas a regra só será realmente segura após validação de slots e direito VIP no servidor.
- O centro é **transparente** para o viewport 3D da Unreal, não é RenderTexture ou imagem gerada. A cena `Entry` atual é vazia e nenhum asset visual/character mesh/cenário foi adicionado neste commit; portanto ainda NÃO corresponde ao visual final das imagens.
- Não houve mudanças no mapa do mundo, Gameplay, servidores ou API do site. C40 permanece como fonte da lógica original: `login_view.lua`, `login_select_role_view.lua`, `login_ctrl.lua`, `RoleItem.prefab`.

## Próximos componentes essenciais

1. LoginServer: verificar sessão do site em canal confiável, vincular `account_id`, buscar/criar personagens em banco **do gameplay** (não no `mistland_auth`), listar 7 slots com bloqueios vindos do servidor; impor 4+3 e VIP no backend.
2. Cena 3D: criar no Editor Unreal um mapa apropriado de criação/seleção, compor assets de fantasia oriental e iluminar cena; spawnar avatar real fullbody com câmera de criação. O centro transparente já permite integrá-los.
3. Customização real: ligar os sliders a **morph targets, rigs, blendshapes e materiais** do personagem e anexar cabelo/trajes/acessórios reais; salvar/aplicar preset no servidor. Sem mesh/morph targets importados, os sliders ainda não modificam geometria.
4. Admissão: validar seleção e propriedade do personagem, permissão VIP, identidade e token de entrada pelo WorldServer antes de abrir o mundo. Proibir bypass em Shipping.

## Teste local

1. Pull da main, recompilar UE 5.8, iniciar Apache+MySQL (C39).
2. Abrir `Entry` e fazer login real no site. Em build de desenvolvimento, a página de **seleção de personagens (prévia)** deve abrir. Não há personagens falsos.
3. Confirmar **4 slots normais + 3 VIP**, clicar `PERSONALIZAR (PREVIA LOCAL)`, navegar pelas cinco classes e duas opções de corpo, oito categorias, presets, paletas e sliders; inserir nome; a criação deve negar sucesso fictício.
4. Clicar `VOLTAR PARA PERSONAGENS` e `VOLTAR AO LOGIN`. O mundo permanece acessível pelo botão de desenvolvimento já existente no login, sem mudança de autorização real.
5. Verificação compilação/runtime ainda precisa ser executada na máquina UE5.8. Publicação GitHub não prova compilação.

Atenção: esta é uma primeira implementação **funcional da interface Slate**, não a finalização das telas AAA. A arte do cenário e a geometria de personalização exigem assets e trabalho no Unreal Editor, não podem ser implementadas fielmente apenas com arquivos C++ em Git.
