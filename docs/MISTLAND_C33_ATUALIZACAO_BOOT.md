# MistLand — C33: a primeira tela é o atualizador

## Decisão de produto (correção do C32)

**Antes de login, seleção de personagem ou mundo, a primeira tela do cliente deve consultar versões e conferir/baixar atualizações.** A tela inicial `Entry` criada no C32 é provisória e não deve ser tratada como frontend definitivo. A implementação de atualização em rede **ainda não existe** no cliente Unreal; este checkpoint registra a ordem correta sem inventar sucesso na verificação nem bloquear a gameplay existente.

## Comportamento comprovado do cliente Unity original

- `Assets/Game/Lua/init/init_ctrl.lua`: cria tela de loading, consulta configurações de inicialização e versões remotas, expõe progresso e chama os passos de atualização. O servidor original retornava `version_info` e `assets_info` e indicava URLs de download.
- `Assets/Game/Lua/update.lua`: compara a versão do pacote instalado com a remota. Quando há atualização obrigatória do aplicativo, exibe aviso e caminho para obter o aplicativo novo; caso contrário prossegue para a atualização dos recursos.
- `Assets/Game/Lua/init/init_download.lua`: baixa o manifesto remoto de Lua e o manifesto de AssetBundles, obtém configuração de recursos obrigatórios, encontra pacotes pendentes comparando cache/local com a versão do manifesto, realiza os downloads e só após conclusão faz `PushCtrl(require("init/init_require"))`.
- `Assets/Game/Lua/init/init_require.lua`: inicia os módulos do jogo gradualmente. Após preload, o `init_ctrl.lua` prepara a cena e usa `LoginCtrl.Instance:StartLogin`.

Não portar literalmente a infraestrutura Lua, AssetBundle, serviços de SDK e hosts históricos. Preservar **ordem, regras de conclusão e tratamento de falhas** em módulos Unreal.

## Ordem exigida no MistLand

```text
Abre MistLand
   -> Tela inicial: procurando atualizações
   -> Consulta versão do executável + versão do conteúdo
   -> Compara manifestos remotos com instalações/cache locais
   -> Sem atualização: confirma integridade e avança
   -> Com atualização de conteúdo: download, integridade, instalação segura, possível reinício
   -> Com atualização obrigatória do executável: exige versão nova / atualizador externo
   -> Erro de conexão ou manifesto inválido: exibe erro e opção de tentar novamente, não diz "atualizado"
   -> Quando a atualização foi efetivamente concluída e validada: Login
   -> Seleção de personagem autenticada
   -> Acesso ao mundo permitido pelo servidor
```

## Requisitos de implementação futura

- Manifesto consultado por HTTPS de origem controlada, com versão do aplicativo, versão do conteúdo, tamanho/URL/hashes de artefatos, plataforma, compatibilidade e política de obrigatoriedade.
- Não confiar apenas no número de versão: verificar integridade do manifesto e dos arquivos, considerar assinatura/autenticidade da publicação. Impedir URLs arbitrárias retornadas por origem não confiável e path traversal na gravação de pacotes.
- Download resumível, local temporário e instalação atômica/rollback para não corromper uma build parcialmente atualizada.
- Atualização do executável, DLL ou conteúdo já carregado pode exigir **launcher externo e reinício**; não sobrescrever binários em uso. Consultar capacidades oficiais da distribuição Unreal (IoStore/pak/patch).
- Mostrar apenas status e progresso reais: conferindo, baixando X/Y bytes, verificando integridade, instalando, atualização concluída, erro/tentar novamente. Sem progresso fabricado.
- Não permitir que build de produção entre no login quando a verificação obrigatória falhar. Modo de desenvolvimento local pode preservar um acesso explícito ao mundo, sempre identificado como bypass de desenvolvimento e excluído do Shipping.
- O LoginServer do MistLand é um serviço de login; distribuição de patches/manifesto deve ser serviço próprio do website/CDN/launcher ou endpoint bem definido, não improvisado no handshake de sessão.
- **O repositório `liupohd/MistLand_Server` na main, inspecionado neste checkpoint, não contém um serviço próprio de distribuição de versões/patches.** O código do `src/loginserver/main.cpp` contém apenas protocolo interno simples; o `src/launcher/main.cpp` inicializa serviços internos. A inspeção complementar do C34 confirmou o site legado no Drive (ver seção abaixo).

## Estado atual e próximo passo

- C32 ainda abre `/Engine/Maps/Entry` com menu provisório e botão de desenvolvimento em builds não-Shipping, sem validação de versões. Isso **não satisfaz** o requisito do atualizador.
- Não alterar mapa, personagem, câmera, C31 MoviePlayer, servidor dedicado, nem fingir que a comparação acontece.
- Próximo bloco funcional: definir/publicar o **manifesto real e o serviço de atualização**; em seguida conectar o cliente Unreal para comparar versões e aplicar patches antes de exibir o login.
- Outros ajustes de boot ainda podem ser definidos antes de alterar o runtime.

Fontes auditadas: Google Drive do Unity em `Assets/Game/Lua/init/init_ctrl.lua`, `init_download.lua`, `init_require.lua` e `Assets/Game/Lua/update.lua`; repositório servidor `liupohd/MistLand_Server` na main.

## C34 — Site original confirmado como origem da verificação (2026-11-08)

- Site original no Drive: `www/api/`, sob o diretório `www` do projeto antigo. Arquivos verificados: `getserverand003.php`, `version.txt` e `update.lua`.
- `Assets/Game/Lua/init/global_config.lua`: configura `init_urls` para chamar o endpoint `/api/getserverand003.php` do site (ou URLs alternativas por canal/arquivo). O cliente envia na consulta dados de versão local do pacote e recursos.
- `www/api/getserverand003.php`: responde JSON com `param_list` (inclui URLs de download e controles de atualização), `server_info` (compatibilidade legada) e `version_info`.
- `version_info.package_info` expõe versão do executável, URL, tamanho e MD5 no formato antigo; `version_info.assets_info` vem de `www/api/version.txt`. A cópia acessada de `version.txt` contém identificador de versão e um `file_list` apontando para `list.zip`, sem hash criptográfico completo de artefatos naquele arquivo.
- `getserverand003.php` também transmite `update.lua` do site codificado em base64 como `version_info.update_data`. O código legado do cliente usa `loadstring` para interpretar código remoto; **NÃO copiar esse mecanismo** para o novo cliente Unreal. A atualização nova deve consumir somente manifestos de dados declarativos autenticados/assinados, nunca código executável recebido do site.
- Na **cópia examinada**, `param_list.update_package=false` e `param_list.switch_list.update_assets=false`: portanto não alegar que o patch está ativado nesse snapshot. O funcionamento do site atualmente publicado na internet, sua hospedagem e endpoint HTTPS ativo **não foram validados**.
- A nova arquitetura mantém exatamente essa divisão: **Site/API de atualização** primeiro; **LoginServer** somente após atualizar; **World/InstanceManager** após autorização. Adaptar JSON, HTTPS, integridade e publicação de patches ao sistema atual, sem reutilizar endereços antigos embutidos no Lua/PHP.
- O repositório atual `liupohd/MistLand_Server` não precisa assumir o papel de CDN ou atualizador. A implementação será feita na camada do site e no cliente Unreal, quando o contrato de manifesto estiver definido.
