# Desk Hub

Uma central de mesa com menu, feita com um Wemos D1 R1 (ESP8266), uma tela 12864 e um joystick. Hoje tem dois apps, e outros virão:

- **Jogos:** placares de futebol pelo Wi-Fi, com os dados da ESPN. Mostra o último e o próximo jogo de um time, ou a rodada de um campeonato, e quem fez os gols.
- **Pomodoro:** foco, pausa e pausa longa depois de quatro focos. Continua contando com outra tela aberta e, quando o tempo acaba, a tela pisca até você mexer no joystick.

![Telas do aparelho](docs/screens.png)

*Telas do aparelho (jogos de exemplo)*

Quer montar o seu? Siga o [guia de montagem](docs/build-guide.md), do material até o primeiro teste.

## Ligações

| Peça | Pino | Wemos D1 R1 | GPIO |
|---|---|---|---|
| Tela | VSS | GND | |
| Tela | BLK | GND | |
| Tela | VDD | 5V | |
| Tela | BLA | 5V (emenda no fio do VDD) | |
| Tela | RS | D3 | 5 |
| Tela | RW | D11 | 13 |
| Tela | E | D13 | 14 |
| Tela | PSB | vazio | |
| Joystick | GND | GND | |
| Joystick | +5V | **3V3, nunca no 5V** | |
| Joystick | VRy | A0 | |
| Joystick | SW | D6 | 12 |
| Joystick | VRx | vazio | |

![Diagrama de ligação](docs/wiring-diagram.png)

- **A placa é a D1 R1**, no formato do Arduino Uno. Na D1 R2 e na D1 mini, os mesmos nomes (D3, D6...) são outros pinos. Por isso o código usa os números de GPIO.
- **Não ligue o RS no D10 (GPIO15).** Esse pino é lido na hora de ligar e pode impedir a placa de iniciar.
- **O joystick fica com os pinos para baixo**, por isso usa o VRy. A placa só tem uma entrada analógica.
- A tela é uma ST7920 de 5V, usada em modo serial.

### Alimentação

Use o micro USB, com 5V. Com um carregador fraco, a placa não iniciou ao ser plugada e a tela ficou só azul; na USB do computador funcionou. Se isso acontecer, troque o carregador.

## Instalar e gravar

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software).
2. Nas preferências da IDE, em URLs adicionais de placas, cole `http://arduino.esp8266.com/stable/package_esp8266com_index.json`.
3. No gerenciador de placas, instale **esp8266**.
4. No gerenciador de bibliotecas, instale **U8g2** (olikraus) e **ArduinoJson** (Benoit Blanchon), versão 7.
5. Na pasta `desk_hub`, copie `secrets_example.h` para `secrets.h`:

   ```sh
   cp desk_hub/secrets_example.h desk_hub/secrets.h
   ```

6. Abra `secrets.h` e preencha `WIFI_NAME` (nome da rede) e `WIFI_PASSWORD` (senha). A rede precisa ser de **2,4 GHz**. Esse arquivo fica fora do Git.
7. Abra `desk_hub/desk_hub.ino`, escolha a placa **LOLIN(WeMos) D1 R1** e a porta, e clique em Carregar.

Para só compilar pelo terminal, com o `arduino-cli`:

```sh
arduino-cli compile -b esp8266:esp8266:d1 desk_hub
```

## Comandos do joystick

Não mexa no joystick enquanto o aparelho liga: é nessa hora que ele mede o centro.

| Onde | Para os lados | Clique | Segurar 1 s e soltar |
|---|---|---|---|
| Menu | escolhe o app | abre | |
| Pomodoro, no ajuste | muda o tempo | inicia | troca entre minutos e segundos |
| Pomodoro, já iniciado | | pausa ou continua | volta para o ajuste |
| Jogos, na lista | escolhe o time ou campeonato | abre | |
| Jogos, num jogo ao vivo ou encerrado | troca de jogo | mostra os gols | volta para a lista |
| Jogos, num jogo que não começou | troca de jogo | atualiza | volta para a lista |
| Jogos, nos gols | troca de página | volta para o jogo | volta para o jogo |

Em qualquer tela, **segurar 2,5 s volta ao menu**, sem parar o Pomodoro.

Nos gols, a casa fica à esquerda e o visitante à direita; (P) é pênalti e (C) é gol contra. Durante uma busca, o joystick pode demorar alguns segundos para responder.

## Onde mexer

Os arquivos ficam em `desk_hub/` e aparecem como abas na Arduino IDE.

| Para mudar | Arquivo |
|---|---|
| Times e campeonatos | `sources.h` |
| Nome e senha do Wi-Fi | `secrets.h` |
| Pinos, fuso horário, focos até a pausa longa, sentido do joystick | `config.h` |
| Menu e lista de apps | `menu.cpp` |
| Tempos iniciais, regras e tela do Pomodoro | `pomodoro.cpp` |
| Busca na ESPN, placares e gols | `matches.cpp` |
| Leitura do joystick e do botão | `input.cpp` |
| Inicialização da tela e desenhos comuns | `display.cpp` |

### Adicionar um time ou campeonato

Copie uma linha de `SOURCES`, em `sources.h`, e troque o nome e o código:

```cpp
{ "Barcelona", TEAM,   "83" },
{ "Premier",   LEAGUE, "eng.1" },
```

O código do time é o número no endereço da página dele na ESPN. Nomes com até 12 letras cabem melhor.

### Adicionar uma tela

1. Crie `nome.h` e `nome.cpp` em `desk_hub/`, com as funções de ícone, desenho, botão e joystick. Use `pomodoro.h` como modelo.
2. Em `menu.cpp`, inclua o `.h` e ponha uma linha em `APPS`. O último campo é uma função que roda sem parar com a tela aberta, ou `nullptr`.

## Pastas

- `desk_hub/`: código do aparelho
- `docs/`: guia de montagem e imagens
- `app/`: futuro app em Flutter

## Licença

[MIT](LICENSE). Pode usar, copiar e modificar, mantendo o aviso de autoria.
