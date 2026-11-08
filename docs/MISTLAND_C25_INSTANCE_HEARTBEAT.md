# MistLand — C25 • Heartbeat da instância Unreal

O GameMode do Dedicated Server usa os mesmos `InstanceId`, `-port` e `InstanceToken` recebidos do MistLand_InstanceManager; nenhuma opção de linha de comando nova.

Após `StartPlay`, o mundo envia `READY <id> <port> <token>`. Se o InstanceManager responder `READY_ACK`, ativa o timer de manutenção de 3 segundos. A cada intervalo envia `HEARTBEAT <id> <port> <token>` esperando `HEARTBEAT_ACK`. Se perder comunicação, volta ao modo de registrar `READY` nas tentativas seguintes. O token jamais aparece no log da Unreal. Inputs, movimentação e montagem de animação continuam no Character e AnimInstance de C24.

O **servidor C++ próprio** implementa a outra metade deste contrato: prazo de 10 segundos para o heartbeat, expiração para PENDING e o mesmo registro READY para recuperar. Sem atualizar o servidor C++, a versão antiga vai responder `ERR_UNSUPPORTED` para heartbeat e o cliente dedicado tentará registrar READY novamente; por isso atualizar os dois checkpoints é necessário.

Limitações: esse canal fica em 127.0.0.1:42030 e usa um token de inicialização, não TLS nem credenciais robustas; somente desenvolvimento local. READY confirma StartPlay e presença de heartbeat, não autentica jogadores, não prova porta UDP pública nem valida inventário/atributos. Os sockets continuam síncronos no GameMode, com espera de resposta limitada a 350ms, e não devem ser transportados a produção sem mover I/O para uma execução apropriada. O executável dedicado Unreal ainda precisa ser empacotado para validação integrada.

Não cria outra thread, daemon, Pawn, branch, projeto, testes paralelos, assets .uasset, nem mexe na esquiva C18 / câmera C20 / controle C21.
