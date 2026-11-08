# MistLand — C35: consulta real de atualização pelo site antes do login

## Entregas

- O site definitivo `liupohd/htdocs`, checkpoint **C02**, tem `api/mistland/manifest.php` e `api/mistland/releases.json`: contrato JSON puro (sem execução de `update.lua`) para Windows, Android e iOS.
- `UMistLandGameInstance` consulta a rota pelo módulo HTTP nativo da Unreal quando o frontend Entry aparece.
- Estados expostos para UI/Blueprint: `NotStarted`, `Checking`, `UpToDate`, `UpdateRequired`, `Failed` com mensagem correspondente.
- UI inicial C32 passa a exibir título de atualização, indicador ativo somente durante a consulta, resultado e botão de tentar novamente. Login não é apresentado como concluído.
- Valida HTTP 200, JSON, service/schema, plataforma, canal, versões e arquivos; falha ou resposta incompatível NÃO equivale a atualizado.
- Compara a versão local `ProjectVersion=0.1.0` com `latest_client_version` e `minimum_client_version`; conteúdo local `BundledContentVersion=0` com o remoto. Se o manifesto indicar pacote ou versão nova, bloqueia a conclusão e avisa que o instalador/download ainda não foi implementado.
- Timeout HTTP de 15 s, tamanho de JSON limitado a 64 KiB; callbacks com referência fraca e cancelamento de solicitação em `Shutdown`.
- HTTPS é obrigatório para endpoints externos. HTTP só é aceito em `127.0.0.1`/`localhost` em builds não-Shipping.
- O botão local `ENTRAR NO MUNDO (DESENVOLVIMENTO)` continua **bypass explicitamente de desenvolvimento** disponível apenas em builds não-Shipping e `NM_Standalone`. Ele não autentica e não é apresentado como atualização concluída.
- **Produção:** a interface só marca `UpToDate` após validação. A conexão com LoginServer ainda é futura e não há widget de login nem bypass em Shipping.

## Configuração

No site local `C:\\xampp\\htdocs`, após Pull de `liupohd/htdocs`, iniciar Apache. Testar num navegador:
`http://127.0.0.1/api/mistland/manifest.php?platform=windows`

No Unreal, `Config/DefaultGame.ini`:
```ini
[/Script/EngineSettings.GeneralProjectSettings]
ProjectVersion=0.1.0

[MistLandUpdates]
ManifestUrl=http://127.0.0.1/api/mistland/manifest.php
BundledContentVersion=0
```
Ajustar `ManifestUrl` para o HTTPS real do site ao publicar; não commitar credenciais. Reabrir o editor para reler as configurações.

## Teste na máquina do jogo

1. Atualizar **ambos** os repositórios (site e cliente) pela main. Iniciar Apache/XAMPP, confirmar a rota no navegador.
2. Compilar Unreal 5.8 e abrir Entry em Play/Standalone. Status deve evoluir de `Consultando versoes...` para `Cliente 0.1.0 e recursos 0 atualizados...` **somente** com resposta HTTP 200 e manifesto válido.
3. Desligar Apache, apertar `TENTAR VERIFICAR NOVAMENTE`: deve informar erro de conexão, nunca concluído.
4. Publicar, quando houver de fato um release novo, um `latest_client_version` maior ou `content_version` diferente: o cliente deverá marcar `UpdateRequired` e avisar que downloader/instalador ainda é pendente (sem trocar executáveis ou arquivos).
5. Jogar apenas pelo botão de desenvolvimento em build não-Shipping; mapa e servidores não foram alterados.

## Limites conhecidos

- Este **não é ainda um atualizador automático de arquivos**: não baixa/instala/reinicia, não calcula hash de artefatos e não autentica contas. Essas partes exigem catálogo confiável de artefatos e estratégia de instalação atômica do Unreal.
- O manifesto de desenvolvimento inicial tem `files:[]`, versões `0.1.0` e conteúdo `0`: significa apenas que o site não publicou novos pacotes.
- Um domínio publicado para jogadores deve usar HTTPS e publicar o manifesto em canal estável/produção com processo de publicação seguro. O site antigo embutia código Lua base64, comportamento que não será repetido.
- Ainda não foi compilado nesta execução; confirmar build e funcionamento pela Unreal local antes do próximo bloco.
