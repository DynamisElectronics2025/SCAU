# SCAU_DP16-VER1

In questa repo è contenuto il firmware di SCAU DP16

### Tabella contentende i part number degli integrati utili per il firmware

| Name            | Model                                                                                                                                    |
|:--------------- |:----------------------------------------------------------------------------------------------------------------------------------------:|
| Microcontroller | STM32F042G6U7                                                                                                                            |
| ADC             | [ADS1158](https://www.ti.com/lit/ds/symlink/ads1158.pdf?ts=1746882816723&ref_url=https%253A%252F%252Fwww.ti.com%252Fproduct%252FADS1158) |
| INA             | [AD8556](https://www.analog.com/media/en/technical-documentation/data-sheets/AD8556.pdf)                                                 |

---

## Istruzioni per l'uso

Il firmware di SCAU è modificabile, nel file scau.c si possono modificare i registri dell'ADC, il GAIN e OFFSET dell'INA della LoadCell

### Modificare i registri dell'ADC:

Nel file *scau.c* c'è una struct che verrà poi utilizzata per la programmazione. Modificandola il firmware riscriverà i nuovi registri. 
Utilizzare all'interno della repo nella cartella  *_TOOLS* per convertire il valore dei registri in esadecimale.

### Modificare GAIN e OFFSET dell'INA:

All'interno della funzione *SCAU_Init* c'è una chiamata alla funzione *SCAU_progLoadcell(...)*, modificando i parametri di questa chiamata si può modificare GAIN e OFFSET dell'INA.

- Parametro 1: valore di GAIN1 (0-7)

- Parametro 2: valore di GAIN2 (0-127)

- Parametro 3: valore di OFFSET (0-255)

Qui la tabella dei valori ammissibili e della formula per calcolare l'offset (riferirsi sempre al datasheet):

![tabella](.\Resource\Tabella%20valori%20GAIN.png)

![Formula](.\Resource\VDAC_formula.png)

---
