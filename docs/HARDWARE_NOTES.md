# Notas Técnicas de Hardware — Fosi Audio K5 Pro (`K5PRO_V0.4`)

Este documento registra o levantamento de circuito, medições reais em bancada e cuidados práticos observados durante o desenvolvimento e instalação do mod na revisão **`K5PRO_V0.4`**.

![Visão geral da PCB K5PRO_V0.4](images/pcb_top_overview.jpg)

---

## 1. Principais Blocos Identificados na PCB

- **Controle de energia e entradas (`U8`):** microcontrolador SOIC-16 responsável pela leitura do botão push do potenciômetro `A50K`, controle do MOSFET de alimentação principal, seleção de entrada (`USB` / `OPT` / `COA`) e LEDs indicadores.
- **Interface USB / DAC (`1700 B1-U6C`):** processador de áudio USB alimentado após o barramento chaveado de `5 V` e reguladores LDO de `3,3 V`.
- **Receptor S/PDIF (`MS8412`):** decodificador para entradas óptica e coaxial.
- **Regulação de tensão:**
  - Dois capacitores eletrolíticos SMD `470 µF / 10 V` próximos à porta USB-C, separados por um MOSFET chaveador (SOT-23).
  - Resistor série `R13` (`1R00` = `1 Ω`) entre o `470 µF` chaveado e a linha que alimenta `C46` (`220 µF / 16 V`) e o setor digital USB.
  - Conversor DC-DC com indutor `4R7` gerando os barramentos da etapa analógica (`220 µF / 16 V` + diodos `D2`/`D10`).
  - Reguladores LDO `662K` (`3,3 V`) para a lógica digital.
- **Etapa analógica e proteção:** amplificadores operacionais `NE5532`, multiplexador analógico `HEF4053BT` e relé de saída Omron `G6K-2P-Y 5VDC`.

---

## 2. Medições Reais de Bancada (`DCV 20`, referência na carcaça USB-C)

| Ponto Medido | DAC Desligado (Standby) | DAC Ligado | Notas |
|---|---:|---:|---|
| Cap `470 µF 10 V` inferior — base `+` | `4,98 V` | `4,90 V` | Alimentação `VBUS` sempre presente com PC ligado |
| Cap `470 µF 10 V` superior — base `+` | `0,02 V` | `4,90 V` | Barramento `+5 V` chaveado pelo MOSFET |
| Cap `C46` (`220 µF 16 V`) — base `+` | `0,00 V` | `4,90 V` | Alimentação pós-`R13` para setor USB / LED `D9` |
| Botão `A50K` — pad **interno** (verso) | `+4,38 V` | `~3,0–3,5 V` | Linha de sinal (pull-up de alta impedância) |
| Botão `A50K` — pad da **borda** (verso) | `0,00 V` | `0,00 V` | Retorno do botão (`Emissor` do PC817) |

---

## 3. Decisões de Projeto e Lições Aprendidas

### 3.1 Por que NÃO usar o pino do botão como sensor de estado
Embora a tensão no pad interno do botão caia de `~4,38 V` (desligado) para `~3,0–3,5 V` (ligado), conectar `P2` (mesmo via `10 kΩ`) a esse nó **não é recomendado**:
1. A linha do botão possui pull-up de alta impedância — drenar corrente pelo pino `P2` pode acionar parcialmente o LED interno `D9` ou gerar acionamentos falsos.
2. A margem entre `~3,5 V` e `~4,38 V` é estreita e sensível a variações de `VBUS` na porta USB.

O barramento chaveado (`0,02 V` vs `4,90 V`) oferece quase `5 V` de excursão com baixa impedância e zero interferência no botão.

### 3.2 Ponto alternativo de `GND`
A carcaça metálica da porta USB-C dissipa muito calor e dificulta a aderência de solda com ferros de baixa potência. Os pinos *through-hole* de aterramento do conector óptico ou dos conectores RCA no verso (após validação de resistência `< 1 Ω` contra a carcaça USB-C) oferecem soldagem muito mais limpa e resistente.

### 3.3 Cuidado com o resistor SMD `R13` (`1R00`) e trilhas USB `D+`/`D-`
- O resistor `R13` (`1 Ω`) conduz a alimentação do barramento chaveado até o capacitor `C46` (`220 µF / 16 V`) e o setor USB (`1700 B1-U6C`).
- Logo abaixo de `R13` passam o par diferencial **USB `D+`/`D-`** vindo do supressor ESD `E5R`.
- **Evite soldar fios diretamente sobre `R13`**: esforço mecânico ou aquecimento prolongado pode romper os terminais do SMD, interrompendo a alimentação do setor USB (o relé ainda chega a clicar, mas o LED interno `D9` e o dispositivo USB no Windows deixam de responder). Para o sensor opcional, prefira o terminal `+` do capacitor `470 µF` superior ou do `C46`.

### 3.4 Comportamento de `Power-On Reset` e carga residual
Após o desligamento do PC, os capacitores da fonte ATX e do próprio DAC mantêm tensão residual por ~10–15 segundos. Como o ATtiny85 permanece em `SLEEP_MODE_PWR_DOWN` (baixa corrente), ciclos de desligar e religar em menos de ~10 segundos podem não derrubar `VCC` abaixo do limiar de *Power-On Reset* (POR), mantendo o MCU em *sleep*. Em uso normal (intervalo ≥ 15 s), o reset ocorre de forma limpa.

### 3.5 Deep Sleep e Consumo Real da Placa Digispark
O firmware desabilita `ADC` (`ADEN`), buffer digital de `PB2` (`DIDR0`), periféricos (`power_all_disable()`), interrupções globais (`cli()`) e `BOD` (`sleep_bod_disable()` quando suportado pela revisão do chip/toolchain) antes de executar `sleep_cpu()` em `SLEEP_MODE_PWR_DOWN`.

Isso garante a parada completa do clock da CPU (objetivo principal para evitar EMI próximo aos `NE5532`). Contudo, a placa Digispark montada ainda consome ~2–5 mA devido ao LED de energia e ao regulador 78M05 on-board — irrelevante para uma porta USB de 500 mA.
