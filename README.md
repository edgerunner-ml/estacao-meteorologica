# Mini estação meteorológica — ESP8266 + BME280 (Nuvem / ThingSpeak)

Este pacote contém todos os códigos do projeto completos e prontos para uso.

## Arquivos incluídos

- **`estacao_meteorologica_nuvem.ino`** — firmware completo para o ESP8266 (dashboard local, CSV no LittleFS, gráficos de 24 h e envio automático dos 7 campos para o ThingSpeak a cada 60 s).
- **`pagina_dashboard.h`** — interface do dashboard local armazenada na flash do ESP8266 (`PROGMEM`). Deve ficar na **mesma pasta** do arquivo `.ino`.
- **`index.html`** — dashboard web adaptado para ler os dados públicos do canal **3628335** no ThingSpeak e rodar no GitHub Pages (ou localmente no navegador).

## Campos configurados no ThingSpeak (Channel ID: 3628335)

1. **Field 1:** Temperatura (°C)
2. **Field 2:** Umidade (%)
3. **Field 3:** Pressão Local (hPa)
4. **Field 4:** Pressão Nível do Mar (hPa)
5. **Field 5:** Ponto de Orvalho (°C)
6. **Field 6:** Altitude (m)
7. **Field 7:** Delta Pressão 30m (hPa)

## Como usar

### 1. No ESP8266 (Arduino IDE)
1. Coloque `estacao_meteorologica_nuvem.ino` e `pagina_dashboard.h` na mesma pasta (chamada `estacao_meteorologica_nuvem`).
2. Selecione a placa **NodeMCU 1.0 (ESP-12E)**.
3. Em **Ferramentas > Flash Size**, escolha uma opção com sistema de arquivos (ex.: `4MB (FS:1MB OTA:~1019KB)`).
4. Instale as bibliotecas:
   - `Adafruit BME280 Library`
   - `Adafruit Unified Sensor`
5. Faça o upload e abra o Monitor Serial em **115200**.

### 2. No GitHub Pages
1. No ThingSpeak, abra o canal **3628335**, vá em **Sharing** e selecione **Share channel view with everyone**.
2. Suba **apenas** o arquivo `index.html` para um repositório público no GitHub (nunca suba o `.ino` com sua senha de Wi-Fi e Write API Key).
3. Em **Settings > Pages**, ative a branch `main` e aguarde ~1 minuto para o link ficar online.
