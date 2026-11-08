# MistLand — C40 | Auditoria do legado: seleção e criação de personagens

**Escopo:** auditoria do Unity original que está no Drive. Sem alteração de runtime; não implementar telas ou protocolo falso. O site C04 separou `mistland_auth` do futuro banco de gameplay, e o cliente C39 autentica a conta **somente no site**; o novo `MistLand_LoginServer` ainda aceita apenas comandos internos, sem validar a sessão do site e sem lista/criação real de personagens.

## Fontes inspecionadas

- [`game/login/login_ctrl.lua`](https://drive.google.com/file/d/1htDqiSWUyJIqskJ0VwkB_NZTUwSZv16V/view) — controle de autenticação do jogo, lista, criação e handoff ao GameServer.
- [`game/login/login_view.lua`](https://drive.google.com/file/d/1BZSc_TVBgEkPnfOI2vx4Z0pv_m_R-l-M/view) — estados e callbacks visuais do login, seleção e criação; inclui alterações da fase Unity/Server2.
- [`game/login/login_select_role_view.lua`](https://drive.google.com/file/d/1Bk2n-hzJ9b8egzQAh7bWdKymhXvOjOpc/view) — seleção 3D, células e botão para começar a aventura.
- [`game/login/login_data.lua`](https://drive.google.com/file/d/1Zmv96O8mysw4WvxRE2tYhe_Jpuv4W_42/view) — lista, IDs, nomes, classe/sexo, último acesso e dados de aparência.
- [`Assets/Game/UIs/Views/Login/LoginView.prefab`](https://drive.google.com/file/d/1diTAW0hrAbBp1qR41RXRBAdK3PqN5Zz1/view) — YAML do prefab Unity, com subárvores `SelectRole`, `CreateRole`, `LoginRoot`, `SelectServer` e `Default_login`.
- [`Assets/Game/UIs/Views/Login/RoleItem.prefab`](https://drive.google.com/file/d/1oTa6m8P0yrhhnGKsOZZlS6MgmJbTKYtp/view) — UI da célula, com ícone, nome, nível, máscara e botão de slot extra.
- [Pasta dos Lua de login](https://drive.google.com/drive/folders/1C8psDitME9e_l7ULAq8c5WXq7u8IyagU).

## Fluxo original demonstrado pelos arquivos

1. O antigo `LoginCtrl:StartLogin` abria `LoginView` (`login_ctrl.lua`, linhas ~94–97).
2. No login do jogo, o controlador se inscrevia nos protocolos `SCLoginAck`, `SCRoleListAck`, `SCCreateRoleAck`, `SCUserEnterGSAck`, etc. (`login_ctrl.lua`, linhas ~99–107). A autenticação da conta no PC era uma etapa prévia no `agent/pc/agent_view.lua` e `agent_adapter.lua`.
3. A resposta `SCRoleListAck` alimentava `LoginData:SetRoleListAck` com `count` e `role_list` (`login_data.lua`, linhas ~25–67).
4. Se a lista tinha personagens e retorno válido, mostrava seleção; se retornava o caso legado `result=-6` de lista vazia, mostrava criação (`login_ctrl.lua`, ~312–359; `login_view.lua`, ~992–1059). Alguns modos especiais de auditoria/cross-server ignoravam a seleção e entravam direto; **não reproduzir essas exceções como comportamento geral**.
5. Escolher um personagem preenchia o `role_id`; `BtnOpenAdventure` abria loading e chamava `LoginCtrl.SendRoleReq` (`login_select_role_view.lua`, ~85–99 e ~177–186).
6. Na estrutura de protocolo legada, o servidor respondia com servidor/porta e dados de sessão; o cliente conectava GameServer e aguardava `SCUserEnterGSAck` antes do evento de entrada (`login_ctrl.lua`, ~270–309, ~728–783). Na arquitetura nova, isso se traduz para LoginServer -> Gateway -> InstanceManager -> Dedicated World, exigindo autorização de sessão própria.

## Seleção: estrutura e regras

- `LoginView.prefab`: nó `SelectRole` contém `RoleList` (scroll/list_delegate), `BtnOpenAdventure`, `BtnReturn1` e `SelectRoleEventTrigger`.
- `RoleItem.prefab` contém `RoleItem`, nome, nível, ícones, máscara, destaque e indicador de adicionar personagem.
- O `FlushSelectRoleView` copia os personagens, ordena por `last_login_time` e adiciona uma célula de criação quando `count < 3` (`login_select_role_view.lua`, ~129–153). É um **limite de três slots no cliente legado**; o novo backend deverá aplicar o limite autoritativamente, se mantido.
- Seleção guarda `role_id` e atualiza os dados do personagem atual; preview 3D via `DrawObj`, `HeroPos`, `Camera`, com itens de aparência e acessórios, incluindo roupa, arma, asa e halo (halo está desativado em código nessa cena) (`login_select_role_view.lua`, ~189–380).
- `OnRoleDrag` gira o objeto pela movimentação horizontal (`login_select_role_view.lua`, ~40–44).
- Slot extra chama `OnChangeToCreate`, salvo regra antiga especial de fusão de servidores (`login_select_role_view.lua`, ~86–125). Como o MistLand novo troca CrossServer por instâncias, não herdar essa regra de fusão como política global.

## Criação: estrutura e regras

- `LoginView.prefab`: `CreateRole` tem `ProfContent` com oito toggles `prof_toggle_1..8`, `SexContent` com `SelectMale`/`SelectFemale`, `CreateNameInput`, `CreateConfirmBtn`, `AbilityBG` e área `RoleModel`.
- `login_view.lua`, ~1074–1098, abre criação e seleciona temporariamente uma opção; ~1099–1343 atualiza ícones/descrição, usa `SCENE_BUNDLE[0]` (`W3_TS_ChuangJue_Main`) e CGs/animações `stage_chuchang` e `stage_idle`.
- O código mistura modos históricos: CGs antes vinculados à profissão, depois adaptados para sexo/corpo independentemente de classe (`select_class_id` e `select_sex`), mantendo personagens/modelos temporários. O nó `SexContent` existe no prefab, mas está inativo na cópia YAML inspecionada: é necessário construir/apresentar o controle correto na Unreal em vez de considerar a seleção legada já resolvida.
- `OnClickCreateConfirm` lê `CreateNameInput`, nega nome vazio/conteúdo proibido e envia `LoginCtrl.SendCreateRole(role_name, select_class_id, select_sex)` (~1345–1365). `RandomName` utiliza listas diferentes por sexo (~1368–1392). O limite textual utiliza uma constante genérica do legado; o novo servidor deve definir e validar limites próprios para nome de personagem.
- Na adaptação Server2, `SendCreateRole` já fazia checagem de `MistLandNetwork.IsAuthenticated`, convertia sexo legado 0/1 para `bodyType` 1/2 e selecionava primeiro slot livre da lista retornada pelo servidor. Chamava `MistLandNetwork.CreateCharacter(slot, name, classId, bodyType)` (~497–636).
- O caminho original de `OnCreateRoleAck` colocava o personagem criado na lista e iniciava entrada mediante sucesso do servidor; tratava erros de slots esgotados, nome duplicado ou proibido (~638–686). A nova implementação deve voltar à lista ou realizar entrada conforme decisão de produto, **não confundir clique com criação já persistida**.

## Nota importante sobre a fase antiga Unity/Server2

Os arquivos têm código legado + alterações da migração antiga. Em `LoginCtrl:StartGame` (~849–1233) o código chamava `MistLandNetwork.AuthenticateDevelopment(1001)` — uma autenticação de desenvolvimento fixa — e depois `RequestCharacterList`. Quando a resposta era `0`, criava um objeto compatível com `result=-6`, abrindo a criação. Quando havia entradas, convertia o formato textual `count|id,slot,name,classId|...` para `role_list`. Nessa conversão, `level=1`, `sex=0`, timestamps e aparência são valores temporários. **Não portar o bypass nem tratar esses dados temporários como verdade do jogador**.

O novo C39 possui sessão web em memória, mas não valida ela no `MistLand_LoginServer`. A screenshot enviada confirma login web, não que o personagem foi autorizado pelo jogo.

## Arquitetura recomendada para Unreal 5.8

```text
Entry: loading API de versoes -> tela login/cadastro
       -> site valida conta (mistland_auth)
       -> LoginServer valida sessao web por canal confiavel
       -> LoginServer busca lista de personagens do account_id autorizado
       -> count=0: tela criar personagem
          count>0: tela selecionar (com slot +, no máximo três se mantida regra)
       -> criar: request name,classId,bodyType,cosmetics; servidor valida e persiste
       -> selecionar: request role_id; servidor confere posse e autorização
       -> Gateway/InstanceManager escolhem instancia; token de admissao com escopo/TTL
       -> Dedicated World verifica token, inicia gameplay
```

- **Banco:** manter `mistland_auth` só para identidade, sessão e credenciais; personagens no banco de jogo (nome a definir), ligados por `account_id` estável, sem duplicar senhas.
- **Cliente:** tela de seleção e tela de criação separadas (preferivelmente widget Unreal), cena 3D real com ator/avatar em mundo, câmera e iluminação de fantasia oriental, roxo/dourado. Não usar a cena do mundo do jogo como frontend, nem RenderTexture como substituto visual. Quando escolher classe/corpo, atualizar ator 3D real; os CG/Unity PlayableDirector antigos são apenas referência de comportamento.
- **Regra de segurança:** nome, ownership, classe, sexo/corpo, slots e aparência validados pelo servidor; nenhuma simulação em memória afirmada como personagem real. Sessões web não equivalem a admissão ao mundo.
- **Não migrar:** seleção de servidores S1/S2/S3, CrossServer, SDKs de login e autenticação DEV:1001 nem valores inventados na adaptação Server2. O serviço de instâncias substitui roteamento público de servidores.
- **Etapas de implementação:** (1) validar sessão site->LoginServer, (2) persistir e consultar personagens no banco do jogo, (3) cena e UI seleção 3D, (4) cena e UI criação 3D, (5) autorização e handoff para o mundo. Esses passos podem ser feitos em blocos grandes, mas não declarar a UI como funcional antes de backend real.

## Status deste checkpoint

Pesquisa do conteúdo original concluída, incluindo o YAML dos dois prefabs. Código Unreal e servidor **não** foram alterados neste commit. Não foram feitas compilações locais nem migrations de personagens.
