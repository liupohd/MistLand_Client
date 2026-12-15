# MistLand - Protótipo: Tela de Seleção de Classe

**Data:** 29/11/2026  
**Baseado em:** Referência Sombria + Sunset Character

---

## 1. Objetivo

Criar uma tela de seleção de classe cinematográfica, com personagem no centro, água, ambiente temático e UI limpa.

---

## 2. Estrutura da Tela

```text
┌──────────────────────────────────────────┐
│  [Logo / Nome do jogo]                  │
│                                         │
│  Lista de Classes          Personagem   │
│  (esquerda)                (centro)     │
│                            + Ambiente   │
│                                         │
│  Info da Classe            Stats        │
│  (direita)                 (radar)      │
│                                         │
│              [Criar Personagem]         │
└──────────────────────────────────────────┘
```

---

## 3. Elementos Visuais

| Elemento | Descrição |
|----------|-----------|
| **Personagem** | MetaHuman estilizado no centro, sobre a água |
| **Água** | Reflexos fortes + ripples leves |
| **Ambiente** | Arquitetura temática + céu cinematográfico |
| **Partículas** | Pétalas ou luzes flutuando |
| **UI Esquerda** | Lista vertical de classes com ícones |
| **UI Direita** | Nome, descrição, radar de stats |
| **Botão** | "Criar Personagem" em destaque |

---

## 4. Comportamento

- Trocar de classe anima o personagem e o ambiente levemente
- Água reage com ripples suaves
- UI tem transições suaves
- Câmera faz leve movimento (cinemático)

---

## 5. Implementação no Unreal (ordem)

1. Criar Level de seleção (com água e ambiente)
2. Colocar MetaHuman estilizado
3. Configurar Lumen + pós-processamento
4. Montar UI em UMG
5. Adicionar partículas leves (Niagara)
6. Fazer troca de classe via Blueprint ou GAS
7. Adicionar Sequencer para movimento de câmera

---

## 6. Prioridade de Protótipo

1. Ambiente noturno com água (estilo Sombria)
2. 1 personagem (Sombria)
3. UI básica funcional
4. Troca entre 2 classes
5. Depois expandir para as 6 classes

---

**Documento criado para guiar o protótipo da tela de seleção.**
