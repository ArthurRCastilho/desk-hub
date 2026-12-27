# Monte o seu Desk Hub

Passo a passo para refazer o projeto em casa, do material até o aparelho funcionando. Para saber o que ele faz e como usar, veja o [README](../README.md).

## Material

| Item | Observação |
|---|---|
| Wemos D1 R1 (ESP8266) | Tem o formato do Arduino Uno e um pino escrito D10/SS. A D1 R2 e a D1 mini têm outra pinagem: estas ligações não valem para elas |
| Tela 12864 com ST7920, de 5V | A que tem 20 pinos, de VSS a BLK |
| Módulo de joystick analógico | Com os pinos GND, +5V, VRx, VRy e SW |
| Jumpers | 11 ligações |
| Cabo micro USB **de dados** | Alguns cabos só carregam e não servem para gravar |
| Fonte USB de 5V, com pelo menos 1 A | Pode ser a USB do computador |
| Solda e termorretrátil ou fita isolante | Para uma emenda no fio de 5V |

Você também precisa de um computador com a Arduino IDE e de uma rede Wi-Fi de **2,4 GHz**. O Wi-Fi só é usado pelos Jogos; o Pomodoro funciona sem ele.

## 1. Grave o código

Faça isso primeiro, só com o Wemos no USB, sem mais nada ligado.

1. Baixe ou clone este repositório.
2. Siga [Instalar e gravar](../README.md#instalar-e-gravar), no README. Não pule o `secrets.h`: sem ele o código não compila.
3. Se quiser, troque os times em `desk_hub/sources.h` antes de gravar.

## 2. Ligue a tela

**Tire o cabo USB antes de mexer nos fios.**

![Diagrama de ligação](wiring-diagram.png)

No diagrama, bolinha é emenda; fios que só se cruzam não se tocam.

1. Faça a emenda do 5V: junte o fio do VDD, o do BLA e o que vai no 5V do Wemos. Solde e isole.
2. Ligue os sete fios da tela:

   - [ ] VSS no GND ao lado do 5V
   - [ ] BLK no GND ao lado do D13
   - [ ] VDD no 5V, pela emenda
   - [ ] BLA na mesma emenda
   - [ ] RS no D3
   - [ ] RW no D11
   - [ ] E no D13

3. Deixe o **PSB vazio e nunca o ligue no 5V**, porque pode dar curto. Isso vale para telas que já vêm em modo serial: atrás da placa, a solda do JP6 fica no lado S. Se a sua for diferente, veja antes [Modo serial da tela](#modo-serial-da-tela).
4. Plugue o USB. O menu deve aparecer depois de pouco mais de um segundo. Sem o joystick ligado, é normal a seleção andar sozinha.

### Modo serial da tela

Com tudo desligado, olhe a solda do JP6, atrás da placa da tela:

- **No lado S (serial):** está certo. Deixe o PSB vazio.
- **No lado P (paralelo):** passe a solda para o lado S. Não ligue o PSB no GND com a solda no P, porque isso causa um curto no 5V.
- **Sem solda em nenhum dos lados:** ligue o PSB no GND.

As marcações variam entre fabricantes. Na dúvida, meça com um multímetro: o PSB não pode ter continuidade com o VDD.

## 3. Ligue o joystick

**Tire o cabo USB de novo.** O joystick fica com os pinos para baixo.

- [ ] GND no outro GND ao lado do 5V
- [ ] +5V no **3V3, nunca no 5V**: com 5V ele manda tensão demais para o A0
- [ ] VRy no A0
- [ ] SW no D6
- [ ] VRx vazio

## 4. Teste

Plugue o USB sem encostar no joystick, porque é nessa hora que ele mede o centro. Depois confira:

- [ ] Mexer para os lados troca o app marcado no menu
- [ ] O clique abre o app
- [ ] No Pomodoro, mexer para os lados muda o tempo
- [ ] Em Jogos, abrir um time mostra "Conectando..." e depois um jogo
- [ ] Segurar o botão por 2,5 s volta ao menu

Funcionou tudo? Coloque numa caixa. Meça a sua tela antes de cortar ou imprimir uma: o tamanho varia entre fabricantes.

## Se der errado

| Problema | O que fazer |
|---|---|
| Não compila, falta `secrets.h` | Copie `secrets_example.h` para `secrets.h` e preencha |
| A porta não aparece na Arduino IDE | Teste outro cabo USB, que seja de dados. Se continuar, instale o driver do chip USB da placa, em geral CH340 |
| Fundo aceso, sem nada escrito | Gire devagar o trimpot de contraste atrás da tela (VR2). Se não resolver, confira o [modo serial da tela](#modo-serial-da-tela) |
| Tela só azul ao plugar, e o reset resolve | O carregador é fraco para a partida. Use outro, ou a USB do computador |
| Tela com lixo ou piscando | Encurte os fios. A tela é de 5V e o Wemos manda sinais de 3,3V, no limite do que ela lê |
| A tela inteira pisca, invertendo as cores | É o aviso do Pomodoro. Mexa no joystick |
| Esquerda e direita trocadas | Mude `INVERT_JOYSTICK` para `true` em `config.h` |
| O joystick só responde para cima e para baixo | O A0 está no VRx. Passe o fio para o VRy |
| A seleção anda sozinha | Reinicie sem encostar no joystick. Confira também o fio do A0 |
| "Falta o Wi-Fi" | O `secrets.h` ainda está com os valores do modelo |
| "Wi-Fi não conectou" | Confira o nome, a senha e se a rede é de 2,4 GHz |
| "Sem resposta" ou "Erro ... no site" | A ESPN não respondeu. O aparelho tenta de novo em um minuto |

Os placares vêm de um endereço público da ESPN que não tem documentação oficial. Se a ESPN mudar esse endereço ou o formato, os Jogos param até o código ser ajustado. O Pomodoro não é afetado.
