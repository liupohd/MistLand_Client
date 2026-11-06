# MistLand Client — Unreal Engine 5.8

**Checkpoint C01 — 2026-11-06: base multiplataforma e referencias originais.**

- Cliente novo em Unreal Engine 5.8, C++ e Blueprints.
- Plataformas-alvo: Windows PC, Android e iOS, com qualidade e interface adaptadas por plataforma.
- Gameplay em servidor dedicado Unreal, autoritativo e compartilhado entre as plataformas.
- MetaHuman planejado para o sistema de personagens, sujeito a otimizacoes para mobile.
- Referencia original (somente leitura): [MistLand_client no Drive](https://drive.google.com/drive/folders/1MNH3b4CupIHGVauCfI_1LAyOssnd3T6d), incluindo `u3d_xmad/Assets/Game`, scripts e Lua.
- Codigo original servira para entender regras, UI e fluxos; implementacoes na Unreal serao nativas e adaptadas.

## Regras de desenvolvimento
- Trabalhar diretamente na branch `main` com commits usados como checkpoints.
- Implementar no projeto definitivo; nao criar projetos, branches ou sistemas de teste paralelos.
- Compilar e testar na maquina de desenvolvimento antes de declarar um sistema funcional.
- Preservar os projetos originais apenas como referencia, evitando importar dependencias Unity/Lua diretamente para Unreal sem adaptacao.
- Checkpoint documental: nao significa que integracao, compilacao ou gameplay estejam validados.

## Estado deste checkpoint
Estrutura inicial do projeto Unreal publicada. Os sistemas antigos ainda nao foram portados, e nenhum sistema multiplayer foi validado neste checkpoint.
