# Guia para Executar o Projeto ESP32

Este guia explica como configurar e executar o projeto ESP32, incluindo a simulação virtual com Wokwi e a execução no hardware real.

## Pré-requisitos

- **Visual Studio Code** instalado.
- **Extensão PlatformIO** instalada no VS Code (pesquise por "PlatformIO IDE" na aba de extensões).
- **Conta Wokwi** (opcional, para simulação online): Crie uma conta gratuita em [wokwi.com](https://wokwi.com) se quiser usar a simulação na nuvem.

## Estrutura do Projeto

- `platformio.ini`: Configuração do PlatformIO para o projeto ESP32.
- `wokwi.toml`: Configuração para a simulação Wokwi.
- `src/main.cpp`: Código principal do projeto.
- `include/`, `lib/`, `test/`: Pastas para cabeçalhos, bibliotecas e testes.

## Passo 1: Abrir o Projeto no VS Code

1. Abra o Visual Studio Code.
2. Vá em **File > Open Folder** e selecione a pasta `ESP32` dentro do seu workspace.
3. O PlatformIO deve detectar automaticamente o projeto devido ao arquivo `platformio.ini`.

## Passo 2: Instalar Dependências

1. No VS Code, abra a aba **PlatformIO** (ícone de alienígena na barra lateral esquerda).
2. Clique em **Quick Access > Open PlatformIO Home**.
3. No painel lateral, clique em **Libraries** e instale qualquer biblioteca necessária listada no `platformio.ini` (geralmente já estão configuradas).

## Passo 3: Simulação Virtual com Wokwi

Wokwi permite simular o ESP32 virtualmente sem hardware físico.

### Opção 1: Simulação Local (Offline)

1. Instale a extensão **Wokwi for VS Code** no VS Code (pesquise por "Wokwi" nas extensões).
2. Abra o arquivo `wokwi.toml` para ver a configuração da simulação.
3. No VS Code, pressione `Ctrl+Shift+P` (ou `Cmd+Shift+P` no Mac) e digite "Wokwi: Start Simulator".
4. A simulação deve iniciar, mostrando o diagrama e executando o código.

### Opção 2: Simulação Online

1. Vá para [wokwi.com](https://wokwi.com).
2. Faça login na sua conta.
3. Clique em **New Project** e selecione **ESP32**.
4. Copie o conteúdo do `src/main.cpp` e `diagram.json` para o projeto Wokwi.
5. Clique em **Play** para executar a simulação.

## Passo 4: Compilar e Executar no Hardware ESP32

1. Conecte o ESP32 ao computador via USB.
2. No VS Code, na aba PlatformIO, clique em **Build** (ícone de martelo) para compilar o código.
3. Após a compilação bem-sucedida, clique em **Upload** (ícone de seta para cima) para carregar o código no ESP32.
4. O código será executado automaticamente no ESP32.

## Solução de Problemas

- **Erro de compilação**: Verifique se todas as bibliotecas estão instaladas e se o código em `main.cpp` está correto.
- **Simulação não inicia**: Certifique-se de que a extensão Wokwi está instalada e o `wokwi.toml` está configurado.
- **Upload falha**: Verifique a conexão USB e se o ESP32 está no modo de boot (pressione o botão BOOT durante o upload se necessário).

## Recursos Adicionais

- [Documentação PlatformIO](https://docs.platformio.org/)
- [Documentação Wokwi](https://docs.wokwi.com/)
- [Documentação ESP32](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/)

Se encontrar problemas, consulte os logs na aba **Terminal** do VS Code ou peça ajuda na comunidade.