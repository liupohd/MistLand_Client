# MistLand Client — Unreal Engine 5.8

Novo projeto nativo Unreal para Windows PC, Android e iOS. Gameplay autoritativo em Dedicated Server Unreal, backend modular independente no repositorio MistLand_Server.

## Integracao GameWorld ↔ InstanceManager
O arquivo MistLand_ClientServer.Target.cs configura o alvo dedicado. O GameMode nativo AMistLandWorldGameMode e selecionado no servidor pela chave GlobalDefaultServerGameMode em Config/DefaultEngine.ini.

Quando o mapa de um Dedicated Server chega a StartPlay, esse GameMode le os argumentos -InstanceId, -port e -InstanceToken fornecidos pelo InstanceManager e envia READY para 127.0.0.1:42030. Aguarda a resposta READY_ACK. O codigo nao tenta registrar instancias de clientes comuns.

**Importante:** StartPlay indica que a logica do GameMode comecou, nao comprova que o mundo esta acessivel pela rede externa. O servidor precisa ser compilado e ter seu mapa com conteudo preparado (cook). O mapa inicial Content/Maps/MistLand_World.umap ja foi publicado, mas nao implementa personagens, gameplay ou login autenticado.

## Compilacao dedicada
A documentacao oficial da Unreal 5.8 para Dedicated Servers orienta usar uma versao da Unreal compilada a partir do codigo-fonte. Depois de vincular o .uproject a engine fonte e definir um mapa do jogo em Project Settings > Maps & Modes > Server Default Map, selecione Development Server e compile o alvo MistLand_ClientServer. Cook do conteudo de servidor e empacotamento sao necessarios.

O InstanceManager do backend usa MISTLAND_UNREAL_SERVER_EXE para localizar o executavel empacotado se ele nao estiver no diretorio dos servicos. Nao copie apenas o .exe se o pacote depende de outros arquivos.

## Referencia original
[Cliente Unity/Lua no Drive](https://drive.google.com/drive/folders/1MNH3b4CupIHGVauCfI_1LAyOssnd3T6d), [servidor original](https://drive.google.com/drive/folders/1ijPrDOJjCa81KInbKTTZGwIhN5o1Xkzo) e [sistema web e SQL](https://drive.google.com/drive/folders/1lNZt5LVW_LCDcNGboiV5j082x1jZ7Y1n) sao referencia para reimplementacao nativa.

## Visao e diretrizes de design
A referencia para os proximos checkpoints esta em [docs/MISTLAND_VISAO_E_DIRETRIZES.md](docs/MISTLAND_VISAO_E_DIRETRIZES.md): varios mundos culturais enormes, exploracao fisica sem teleportes de menu para chefes, gameplay de aventura, eventos condicionais e persistentes, reciclagem dos sistemas originais, anti-P2W e controle da inflacao de poder. Este texto e planejamento, nao uma lista de funcionalidades ja entregues.

## Status
C06 compilado localmente pelo desenvolvedor e mapa MistLand_World publicado na main. O GameMode foi compilado na maquina do desenvolvedor; a integracao READY so sera validada depois de gerar e iniciar um Dedicated Server com mapa. Sem projetos, branches ou sistemas de teste paralelos.
