# MistLand — C36: separar tela de atualizacao da tela de login/registro

Pedido: **somente separar as telas**. Sem implementar login, cadastro, rede adicional ou assets de UI.

## Fluxo efetivo

1. O mapa `Entry` continua sendo a entrada do cliente Unreal e exibe exclusivamente a tela de **verificacao de atualizacoes** com nome MISTLAND, indicador de atividade, mensagem de status e botão para nova tentativa.
2. `UMistLandGameInstance::BeginUpdateCheck` consulta a API já existente em `liupohd/htdocs`. A validação continua igual à do C35.
3. Somente quando `SetUpdateStatus(UpToDate)` ocorre, a interface de atualizacao é removida do viewport e substituida por uma **tela própria de LOGIN / REGISTRO**.
4. Essa nova tela informa que o LoginServer ainda não foi conectado. Mostra os botões de Entrar e Criar Conta **desabilitados** até a integração real. **Não transmite dados nem cria contas.**
5. O botão **ENTRAR NO MUNDO (DESENVOLVIMENTO)** aparece somente na tela de login/registro, exclusivamente em builds não-Shipping; continua limitado ao mapa Entry em `NM_Standalone` e agora exige também que a consulta de atualizações tenha retornado `UpToDate`.
6. Em caso de falha na consulta ou `UpdateRequired`, permanece somente na tela de carregamento com a mensagem do motivo e possibilidade de nova tentativa. Não há passagem prematura ao login/registro.

## Preservado

- `MistLand_World` continua como mapa jogável e mapa do Dedicated Server. O login verdadeiro, a seleção de personagem e o downloader continuam pendentes, como nos checkpoints anteriores.
- Uma só `UMistLandGameInstance`; duas interfaces Slate independentes no mesmo mapa `Entry`, sem criar novo `.umap` ou `.uasset` binário.
- Fonte do site `liupohd/htdocs`, endpoints, configurações, C31 MoviePlayer e controles de gameplay não foram alterados.

## Verificação na máquina principal

1. Fazer Pull da `main` em `MistLand_Client` e compilar na Unreal 5.8.
2. Iniciar o Apache (XAMPP) com a API C02 e abrir o mapa Entry no Editor. Dar Play.
3. A tela deve mostrar `ATUALIZACAO DO JOGO` durante a verificação; com resposta HTTP 200 e manifesto compatível, deve trocar automaticamente para `LOGIN / REGISTRO`, sem os textos/botões da atualização.
4. Desligar Apache e tentar novamente: a tela de atualização deve permanecer, com erro e botão de nova tentativa.
5. Com sucesso, o botão de mundo em desenvolvimento deve ficar acessível na tela de conta. A gameplay permanece inalterada.

**Compilação:** código publicado e verificado no GitHub; ainda requer build Unreal local.
