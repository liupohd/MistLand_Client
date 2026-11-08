# MistLand — C37: verificação automática e avanço imediato ao login

## Comportamento requerido

1. Ao abrir o cliente no mapa `Entry`, o `MistLandGameInstance` exibe **somente** a tela inicial de carregamento e executa `BeginUpdateCheck()` automaticamente. Não se clica em nada para iniciar.
2. A consulta HTTP obtém e valida a versão no site PHP MistLand.
3. **Sem atualizações pendentes:** `SetUpdateStatus(UpToDate)` chama `ShowAccountFrontEnd()` diretamente. O widget de loading é retirado do viewport, substituído pela tela de login/registro.
4. **Erro de rede, resposta inválida ou site indisponível:** permanece no loading e mostra `TENTAR VERIFICAR NOVAMENTE`. Esse botão fica invisível durante a consulta e em condições normais.
5. **Atualização necessária:** permanece no loading; não marca a instalação como concluída e não avança para o login. O downloader/instalador seguro e a montagem dos recursos Unreal são a próxima etapa funcional — **ainda não implementada** neste checkpoint.
6. O botão para entrar no mundo de desenvolvimento continua somente na tela de conta, sob os limites C36. Não interfere no dedicado nem em produção.

## O que mudou de C36 para C37

C36 já realizava os itens 1-3. C37 remove a ação manual da tela durante a verificação. A consulta e a transição são automáticas, a nova tela é distinta e não depende de contagem regressiva artificial. Nenhuma porcentagem de download é simulada.

## Verificação na máquina

- Fazer Pull da `main` e compilar Unreal 5.8.
- Com o Apache ativo e manifesto de versão compatível, Play em `Entry`: deve exibir loading durante a requisição e trocar sozinho para `LOGIN / REGISTRO`, sem botão de retry.
- Desligar o Apache e abrir `Entry`: deve mostrar erro e o botão `TENTAR VERIFICAR NOVAMENTE` após a requisição falhar.
- Com manifesto que indique versão de conteúdo divergente: o login não deve aparecer, pois o download/instalação ainda não existe.
- Confirmação de build e do comportamento final depende da Unreal local.

Site e servidor não foram alterados, nem o mundo e a gameplay.
