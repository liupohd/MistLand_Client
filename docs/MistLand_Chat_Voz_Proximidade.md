# MistLand - Chat de Voz por Proximidade (Feira / Muvuca)

**Data:** 09/12/2026  
**Objetivo:** Criar um chat de voz imersivo em áreas cheias (feira, cidade, base) sem ficar irritante

---

## Conceito

Em lugares com muita gente (feira, praça, cidade), o jogador ouve as vozes das pessoas ao redor como se estivesse numa feira real.  
Quanto mais perto, mais alto e claro. Quanto mais longe, mais baixo e abafado.

Não é um canal global onde todo mundo fala ao mesmo tempo.

---

## Como Funciona

### Voz por Proximidade
- Só ouve quem está perto
- Volume diminui com a distância
- Direção do som (esquerda/direita) se possível
- Pessoas muito longe não são ouvidas

### Controle de Volume
- Cada jogador pode ajustar o volume geral de voz
- Pode mutar pessoas individualmente
- Pode mutar o chat de voz por completo
- Opção de “só ouvir amigos / guilda”

### Limite de Vozes Simultâneas
- O jogo prioriza as vozes mais próximas
- Vozes muito distantes são cortadas ou abafadas
- Evita que 50 pessoas falando virem ruído

### Push-to-Talk ou Detecção
- Push-to-talk recomendado (evita microfone aberto o tempo todo)
- Ou detecção de voz com sensibilidade ajustável

---

## Como Evitar Ficar Irritante

| Técnica | Efeito |
|---------|--------|
| Queda de volume com distância | Só ouve quem está perto |
| Limite de vozes ativas | Não ouve todo mundo ao mesmo tempo |
| Áudio espacial | Ajuda a separar as vozes |
| Mute individual e geral | Controle do jogador |
| Filtro de volume baixo automático | Vozes distantes ficam abafadas |
| Opção de “modo silencioso” | Desliga voz de estranhos |

---

## Experiência Desejada

- Chegar numa feira e ouvir várias conversas ao redor
- Conseguir focar em quem está perto
- Não ficar com a cabeça cheia de gente gritando de longe
- Sentir que o lugar está vivo

---

## Implementação Sugerida (Unreal)

- Usar sistema de áudio espacial (Attenuation)
- VoIP com prioridade por distância
- Limite de canais de voz ativos por jogador
- UI simples: volume, mute, indicador de quem está falando

---

## Resumo

Voz por proximidade + queda de volume + limite de vozes ativas + mute.  
Isso cria a sensação de feira cheia sem virar caos irritante.

---

**Documento de chat de voz por proximidade.**
