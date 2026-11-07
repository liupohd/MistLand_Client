# MistLand — Migração do cliente original para Unreal 5.8

**Checkpoint L00: mapeamento, não funcionalidades prontas.** O cliente velho está em `u3d_xmad/Assets/Game` no Drive, com `Lua`, `Scripts`, `UIs`, `Actors` e conteúdos associados. O servidor antigo tem regras próprias de inventário, equipamento, skills, cena e persistência. O plano complementar de autoridade e ordem de migração está no [repositório do servidor](https://github.com/liupohd/MistLand_Server/blob/main/docs/MISTLAND_PORTE_LEGADO.md).

## Diretriz confirmada pelo criador

**Pausar novas mecânicas inventadas antes de portar os sistemas fundamentais do MMORPG antigo.** Não continuar com interação/NPCs genéricos criados do zero; usar o código original como fonte de comportamento e reconstruí-lo nativamente na Unreal 5.8 e no servidor atual. Não copiar scripts Lua da Unity para Unreal esperando que funcionem sem conversão.

A prioridade é **sistemas primeiro, UI depois**, preservando o ritmo em blocos grandes e commits na `main`. O Manny permanece como avatar temporário. Agachamento, slide e stealth ficam guardados para depois.

## Mapa de origem → destino

| Origem no projeto legado | Destino no MistLand Unreal | Autoridade |
| --- | --- | --- |
| `Game/Lua/game`, `Game/Lua/gamenet`, `Game/Lua/gameui` | Fluxos de jogo/entrada e UMG conectados a contratos de dados reais, sem reimplementar regras de servidor no cliente | Cliente exibe e manda intenção |
| `Game/Lua` (`play.lua`, `main.lua`, `startup.lua`, pastas de `manager`) | Inicialização, estados de sessão, conexão/seleção de personagem depois da autenticação real | Backend autoriza, Unreal instancia |
| `Game/UIs`, `Game/Scripts/UI` | Referência de UX, navegação, ícones e comportamento; reconstrução nativa UMG compatível com PC/mobile | Cliente |
| Servidor `gameworld/item/knapsack.cpp` | Modelo replicado ao dono para bolsa/slots, armazém, movimentação, pilhas e divisão; operações autorizadas pelo servidor | Mundo Unreal + persistência backend |
| Servidor `gameworld/equipment/equipmentmanager.cpp` | Slots, equipar/desequipar, atributos derivados de equipamentos, raridade, identificação e afixos | Mundo Unreal + persistência backend |
| Servidor `gameworld/skill/skillmanager.cpp` | Skills modulares, cooldown, alvo, dano/cura, 4 skills + ultimate, balanceamento de classes | Mundo Unreal |
| Servidor `gameworld/scene`, `npc`, `monster`, `task`, `ai` | Atores, NPCs, quests, encontros e drops em locais físicos e persistência | Mundo Unreal |
| Servidor `src/scripts/manager`, `dataaccess`, SQL original | Mapeamento e reescrita versionada de dados/contas/persistência, eventos e transações, sem copiar schema automaticamente | Backend |

### Regras comprovadas no código legado

- `Knapsack::Move` valida origem/destino, armazém, slots disponíveis, lock e expiração; `Split` exige quantidade válida e proíbe divisão de equipamentos/itens com parâmetros.
- `EquipmentManager::PutOn` e `TakeOff` consultam item/tipo/índice, usam inventário para devolver peça e recalculam atributos; por isso porta-se a lógica junto, não apenas a tela.
- `SkillManager` contém verificação de cooldown, seleção/uso de skill, alvo e informações sobre lista de skills. A nova autoridade deve validar tudo no Dedicated Server.

**Essas observações foram verificadas nos arquivos `.cpp` do legado**, mas o layout exato de seus pacotes e todos os contratos de persistência ainda precisam de extração para implementar. Não assumir que velhos parâmetros VIP/upgrades devam sobreviver intactos.

## Ordem prática de blocos

1. **L01:** seleção e identidade do personagem, catálogo/estado de itens, bolsa/armazém e operações mover/dividir com validação e persistência.
2. **L02:** equipar/tirar peça, atributos, raridade, itens não identificados, afixos, itens de qualquer classe, visuais separados das armas.
3. **L03:** combate, skill, cooldown, stamina/recursos, morte e renascimento.
4. **L04:** NPCs/monstros/quests/loot no mundo, conectando ao inventário.
5. **L05+:** guilda, comércio, mercado, forja, dungeon, arena, profissões e eventos reformulados. Nada de menu teleportando diretamente para chefes.

**Integração da UI é a última etapa de cada subsistema**, depois que o código e o protocolo real estiverem conectados. Não duplicar componente de inventário no backend e no cliente ou criar testes em ramificações. O usuário compila no próprio PC usando o código `main`.

## Próxima ação técnica

Inspecionar `knapsack.h`, `itemgriddata.h`, `equipment.h`, handlers de pacote `msguserhandlerItem.cpp`/`msguserhandlerEquip.cpp` e scripts Lua de inventário/UI, reconstruindo **estruturas de dados e operações reais** antes de gerar os componentes UE. O servidor C06 ainda não fornece inventário ou persistência; primeiro devemos corrigir essa lacuna, não disfarçá-la com um inventário local temporário.

**Cuidado com Git LFS:** não enviar assets `.uasset` de pacotes importados no estado atual de cota. Os próximos blocos começam com C++/contratos/documentação.
