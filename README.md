# Fosi Audio K5 Pro — Auto-On Hardware Mod

Modificação de hardware e firmware para ligar automaticamente o DAC/amplificador **Fosi Audio K5 Pro** (PCB revisão `K5PRO_V0.4`) sempre que o computador é ligado, utilizando um **Digispark ATtiny85** e um **optoacoplador PC817**.

- **Placa validada:** `Fosi Audio K5PRO_V0.4`
- **Microcontrolador:** ATtiny85 (Digispark USB-A, 16.5 MHz, bootloader Micronucleus)
- **Build system:** PlatformIO (`atmelavr` / `digispark-tiny`)
- **Status:** Montado, testado em bancada e em operação dentro da carcaça original

> **Aviso:** Esta modificação envolve soldagem direta em placa SMD e invalida a garantia do equipamento. Realize as medições com multímetro antes de soldar, pois revisões futuras de PCB da Fosi Audio podem alterar a pinagem ou o layout.

---

## 1. Motivação e Funcionamento

Por padrão, o Fosi Audio K5 Pro permanece desligado quando recebe alimentação pela porta USB-C, exigindo que o usuário pressione e segure o knob `MODE/VOL` por **2 a 3 segundos** toda vez que liga o PC.

Este mod resolve o problema de forma não invasiva ao caminho de áudio:
1. O Digispark ATtiny85 é alimentado pelo barramento **`+5 V` constante (`VBUS`)** da porta USB-C do próprio DAC.
2. Quando o computador liga, o bootloader Micronucleus aguarda ~5 s e o firmware espera mais `1 s` para estabilização.
3. Opcionalmente, o pino `P2 (ADC1)` lê a linha de **`+5 V` chaveada** do DAC para verificar se ele já está ligado (evitando desligá-lo por engano).
4. Caso o DAC esteja desligado, o pino `P0` aciona o optoacoplador **PC817** por **`2,5 s`**, simulando o *long press* no botão físico com isolamento galvânico.
5. Em seguida, `P0` é mantido em `LOW` e o ATtiny85 entra em **`SLEEP_MODE_PWR_DOWN`** (desligando clock, ADC, buffer digital de `PB2` e BOD quando suportado), eliminando chaveamento digital próximo à etapa analógica de áudio.

```mermaid
flowchart LR
    A["PC Liga (+5V USB-C)"] --> B["Bootloader Micronucleus (~5s)"]
    B --> C["Estabilização (1s)"]
    C --> D{"DAC já está ligado?<br/>(P2 / ADC1 >= 2,5V)"}
    D -- "Não (< 2,5V)" --> E["Aciona PC817 via P0<br/>por 2,5s (Long Press)"]
    D -- "Sim (>= 2,5V)" --> F["Mantém P0 em LOW"]
    E --> F
    F --> G["ATtiny85 Deep Sleep<br/>(SLEEP_MODE_PWR_DOWN)"]
```

Quando o computador desliga e a porta USB corta os `+5 V`, tanto o Fosi K5 Pro quanto o Digispark desligam juntos.

---

## 2. Lista de Materiais (BOM)

| Componente | Especificação | Quantidade | Observações |
|---|---|---:|---|
| Microcontrolador | Digispark ATtiny85 USB-A | 1 | **Não soldar** a barra de pinos (reduz altura interna) |
| Optoacoplador | PC817 / EL817 (DIP-4) | 1 | Isolamento do botão físico |
| Resistor `R1` | `330 Ω`, 1/4 W (aceita `220–470 Ω`) | 1 | Corrente no LED do PC817 ≈ `11 mA` |
| Resistor `R2` | `10 kΩ`, 1/4 W | 1 | Proteção da entrada analógica `P2` |
| Fios | Fio flexível 26–30 AWG | ~40 cm | Cores distintas facilitam a conferência |
| Isolamento | Fita Kapton e/ou termo-retrátil | — | Obrigatório contra a carcaça de alumínio |

<details>
<summary>Código de cores dos resistores (sempre confirmar no multímetro)</summary>

- **`330 Ω`**: 4 faixas = Laranja–Laranja–Marrom–Dourado | 5 faixas = Laranja–Laranja–Preto–Preto–Marrom
- **`10 kΩ`**: 4 faixas = Marrom–Preto–Laranja–Dourado | 5 faixas = Marrom–Preto–Preto–Vermelho–Marrom

</details>

---

## 3. Esquemático e Pinagem

![Esquemático Elétrico](docs/images/schematic.svg)

### Pinagem Física do PC817 (Vista Superior — Padrão Datasheet)

Com a marcação em baixo-relevo (**bolinha `●`**) no canto **superior esquerdo** e as pernas saindo pelas laterais:

```text
                       ┌───────────────┐
   Pino 1 (Ânodo +)  ──┤ ●           4 ├──  Pino 4 (Coletor)
                       │     PC817     │
   Pino 2 (Cátodo -) ──┤ 2           3 ├──  Pino 3 (Emissor)
                       └───────────────┘
     (Entrada LED)                        (Saída Fototransistor)
```

### Tabela de Conexões

| Origem | Componente Intermediário | Destino na PCB `K5PRO_V0.4` | Medição Validada |
|---|---|---|---|
| Digispark `5V` | Direto | Base `+` (prateado) do Cap `470 µF 10 V` inferior | `4,98 V` OFF / `4,90 V` ON |
| Digispark `GND` + PC817 Pino 2 | Direto | Pino `GND` do conector óptico/RCA no verso (`< 1 Ω` p/ carcaça USB-C) ou base `-` do Cap `470 µF` inferior | `0,00 V` |
| Digispark `P0` | Resistor `330 Ω` (`R1`) | PC817 Pino 1 (`●` Ânodo) | `~5 V` por `2,5 s` |
| PC817 Pino 4 (Coletor) | Direto | Botão knob `A50K` — **pad interno** (verso) | `+4,38 V` standby |
| PC817 Pino 3 (Emissor) | Direto | Botão knob `A50K` — **pad da borda** (verso) | `0,00 V` |
| Digispark `P2 (ADC1)` *(opcional)* | Resistor `10 kΩ` (`R2`) | Base `+` do Cap `470 µF 10 V` superior ou `+` do `C46` | `0,02 V` OFF / `4,90 V` ON |

> **Modo simplificado (sem sensor no barramento chaveado):** caso opte por não soldar o fio do sensor na face superior, **não deixe `P2` flutuando**. Ligue o terminal livre de `R2 (10 kΩ)` ao `GND` comum (ou altere `USE_POWER_SENSE` para `false` em [`src/main.cpp`](src/main.cpp)).

---

## 4. Mapas da PCB (`K5PRO_V0.4`)

| Verso — Botão Power e GND Alternativo | Face Superior — Energia `+5 V` e Sensor |
| :---: | :---: |
| ![Mapa Verso](docs/images/pcb_verso_button_map.jpg) | ![Mapa Superior](docs/images/pcb_top_power_map.jpg) |

Para detalhes completos de engenharia reversa da placa, pontos alternativos e lições de montagem, consulte [`docs/HARDWARE_NOTES.md`](docs/HARDWARE_NOTES.md).

---

## 5. Compilação e Gravação (PlatformIO)

### Pré-requisitos
- [PlatformIO Core / VS Code Extension](https://platformio.org/)
- **Windows:** driver USB [Digistump Drivers (`DPinst64.exe`)](https://github.com/digistump/DigistumpArduino/releases) para o bootloader Micronucleus.

### Comandos

```bash
# Compilar o firmware
pio run

# Gravar no Digispark (mantenha a placa DESPLUGADA até o console solicitar)
pio run --target upload
```

Quando o terminal exibir `> Please plug in the device (will time out in 60 seconds) ...`, conecte o Digispark ATtiny85 diretamente à porta USB-A.

> **Solução de erro comum no Windows (`Error 3221225781` / `0xC0000135`):**
> O binário 64-bit `micronucleus.exe` do PlatformIO depende de `libusb0.dll`. Se ocorrer esse erro, copie `Digistump_Drivers\amd64\libusb0.dll` para a mesma pasta de `micronucleus.exe` em `%USERPROFILE%\.platformio\packages\tool-micronucleus\`.

---

## 6. Validação em Bancada (Antes de Soldar no DAC)

Recomenda-se validar o módulo isolado antes de conectá-lo ao Fosi K5 Pro:

1. **Verificação de curto (desplugado, escala `200 Ω`):** confirmar circuito aberto entre `5V` e `GND`, entre os pinos `3` e `4` do PC817 e entre saída (`3`/`4`) e entrada (`5V`/`GND`).
2. **Teste de disparo (escala `2000 Ω` ou Diodo, ponta vermelha no Pino 4 e preta no Pino 3):**
   - Ligue o sensor (`R2`) ao `GND` e alimente o Digispark via USB.
   - Após ~6 s, a saída do PC817 deve conduzir por **`2,5 s`** e retornar a circuito aberto.
3. **Teste de bloqueio:**
   - Desplugue, ligue o sensor (`R2`) ao `5V` e alimente novamente por 10 s.
   - A saída do PC817 deve permanecer aberta o tempo todo.

---

## 7. Montagem Física, Energia do PC e Limitações Conhecidas

- **Posicionamento interno:** devido à baixa folga sob a PCB, o módulo completamente isolado com fita Kapton (incluindo o conector USB-A do Digispark) deve ser acomodado na **face superior**, sobre a área digital central (entre `U8` e `4R7`), longe dos amplificadores operacionais `NE5532` e sem obstruir os trilhos laterais da carcaça.
- **Alívio de tensão mecânica:** fixe os fios à PCB com fita Kapton próximo às soldas para evitar esforço no pad SMD do capacitor `470 µF`.
- **Corte de `+5 V` na USB do PC:** a automação exige que a porta USB corte os `+5 V` quando o PC desliga. Caso sua placa-mãe mantenha a porta energizada em standby, ative **ErP Ready (S4+S5)** na BIOS e desative a *Inicialização Rápida* do Windows.
- **Tempo de descarga residual (~10–15 s):** ao desligar o PC, os capacitores da fonte ATX e o `470 µF` do DAC retêm carga residual por alguns segundos. Se o PC for religado imediatamente (< 10 s), o ATtiny85 pode não completar o *Power-On Reset*; aguardando ~10–15 s (uso normal), o acionamento ocorre de forma consistente.
- **Consumo em Deep Sleep:** o modo `SLEEP_MODE_PWR_DOWN` para o clock e os periféricos internos do chip ATtiny85 (foco em imunidade a ruído EMI no áudio), mas a placa Digispark completa continua consumindo alguns miliampères (~2–5 mA) devido ao LED indicador de alimentação e ao regulador on-board.

---

## 8. Estrutura do Repositório

```text
.
├── .gitignore
├── LICENSE
├── README.md
├── platformio.ini
├── src/
│   └── main.cpp
└── docs/
    ├── HARDWARE_NOTES.md
    └── images/
        ├── pcb_top_overview.jpg
        ├── pcb_top_power_map.jpg
        ├── pcb_verso_button_map.jpg
        └── schematic.svg
```

---

## 9. Referências Técnicas

- **Microchip Technology — ATtiny25/45/85 Datasheet:** <https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-2586-AVR-8-bit-Microcontroller-ATtiny25-ATtiny45-ATtiny85_Datasheet.pdf>
- **Sharp — PC817X Series Optocoupler Datasheet:** <https://www.farnell.com/datasheets/73758.pdf>
- **Micronucleus — ATtiny85 USB Bootloader:** <https://github.com/micronucleus/micronucleus>
- **Digistump Arduino / Windows Drivers:** <https://github.com/digistump/DigistumpArduino>
- **PlatformIO — Digispark USB (`digispark-tiny`) Docs:** <https://docs.platformio.org/en/latest/boards/atmelavr/digispark-tiny.html>
- **Fosi Audio — K5 Pro Product & Manual:** <https://fosiaudio.com/pages/fosi-audio-k5-pro-gaming-dac-headphone-amplifier>

---

## Licença

Distribuído sob a licença **MIT**. Consulte [`LICENSE`](LICENSE) para mais detalhes.
