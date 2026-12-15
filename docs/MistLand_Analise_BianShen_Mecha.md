# MistLand - Análise Completa do Sistema BianShen (Transformação / Mecha)

**Data:** 09/12/2026  
**Fonte:** Pasta `bianshen/` no jogo antigo (Drive)

---

## Visão Geral

O sistema **BianShen** (变身 / Transformação) é um sistema de **Great Soldier / Nomes de Generais** que o jogador adapta e ativa como uma transformação temporária. Foi a base que você tentou transformar em mecha.

Ele não é um mecha de verdade — é um sistema de transformação com equipamentos, potencial e skills.

---

## Estrutura de Arquivos

```
bianshen/
├── bian_shen_ctrl.lua          # Controlador principal
├── bian_shen_data.lua          # Dados e lógica
├── bian_shen_view.lua          # Interface principal
├── bian_shen_head_item.lua     # Item de cabeça
├── bianshen_skill_tip_view.lua # Dicas de skill
├── bianshen_warehouse_view.lua # Armazém
├── equip/                      # Equipamentos da transformação
├── strengthen/                 # Fortalecimento
├── qian_neng/                  # Potencial
├── qing_shen/                  # Qing Shen
└── msg/                        # Mensagens
```

---

## Como Funciona

### 1. Ativação da Transformação
- O jogador possui "Generais" (Great Soldiers) que pode ativar
- Ao ativar, toca um efeito visual (`ShowBianShen`) com animação e som
- Tem cooldown (`GetBianShenCdEnd`)

### 2. Equipamentos
- Cada transformação tem slots de equipamento próprios
- Equipamentos filtrados por `sub_type` (slot + 1500) e qualidade
- Podem ser fortalecidos (strength level)
- Existe armazém específico

### 3. Skills
- Skills normais
- Skills passivas
- Skills de role
- Skills especiais (red skill)

### 4. Potencial (Qian Neng)
- Sistema de pontos/potencial ligado à transformação

### 5. Combinações (Zuhe)
- Combinações entre generais que dão atributos

### 6. Protocolos
- Usa protocolos de `GreateSoldier` (item info, other info, slot info, etc.)

---

## Pontos Fracos (por que o mecha não ficou legal)

| Problema | Detalhe |
|----------|---------|
| É transformação, não mecha | O personagem muda de aparência, não entra em um veículo |
| Equipamentos genéricos | Slots de equipamento normais, não partes de mecha |
| Visual limitado | Efeito de pintura/imagem, não modelo 3D de mecha |
| Progressão rasa | Fortalecimento e potencial existem, mas sem identidade de mecha |
| Sem pilotagem | Não tem controles diferenciados quando transformado |

---

## O que pode ser aproveitado no reboot

- Sistema de slots de equipamento
- Potencial / progressão
- Skills vinculadas
- Armazém específico
- Ativação temporária

---

**Documento de análise do sistema BianShen.**
