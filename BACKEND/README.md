# Backend IoT - Flask + MQTT + TimescaleDB

Este backend em Python utiliza Flask para receber dados de sensores via MQTT e armazená-los no TimescaleDB.

## Requisitos

- Python 3.12+
- uv (gerenciador de dependências)
- Docker
- Broker MQTT rodando (ex: Mosquitto)

## Instalação

1. Instalar dependências:
   ```bash
   uv sync
   ```

2. Iniciar o banco de dados TimescaleDB:
   ```bash
   # Na raiz do projeto
   docker-compose up -d
   ```

3. Configurar variáveis de ambiente (opcional):
   - `DB_HOST`: Host do banco (padrão: localhost)
   - `DB_PORT`: Porta do banco (padrão: 5432)
   - `DB_NAME`: Nome do banco (padrão: iot_data)
   - `DB_USER`: Usuário do banco (padrão: postgres)
   - `DB_PASSWORD`: Senha do banco (padrão: password)
   - `MQTT_BROKER`: Host do broker MQTT (padrão: localhost)
   - `MQTT_PORT`: Porta do broker MQTT (padrão: 1883)

## Execução

```bash
python main.py
```

O backend irá:
- Conectar ao broker MQTT
- Escutar o tópico `p1/esp32/sensores`
- Processar payloads JSON com campos: umidade, temperatura, chama, gas
- Inserir dados no TimescaleDB

## Estrutura

- `main.py`: Aplicação Flask e cliente MQTT
- `database.py`: Conexão e operações no banco de dados
- `pyproject.toml`: Dependências do projeto

## API

- `GET /`: Verificar se o backend está rodando