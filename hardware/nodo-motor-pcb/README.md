# PCB Nodo Motor — Proyecto Tacho (`v1.0`)

Placa de circuito impreso de **2 capas (`100.0 × 80.0 mm`)** para el nodo trasero (vano motor) de la VW T2. Lista para subir directamente a fabricantes como JLCPCB, PCBWay o Eurocircuits.

## 1. Archivos de fabricación

- **`tacho-motor-gerbers.zip`**: Paquete completo listo para subir al fabricante (contiene todos los Gerber RS-274X + fichero de taladros Excellon).
- **`gerbers/`**:
  - `tacho-motor-F_Cu.gtl` — Cobre cara superior (Top Copper)
  - `tacho-motor-B_Cu.gbl` — Cobre cara inferior (Bottom Copper)
  - `tacho-motor-F_Mask.gts` — Máscara antisoldante superior
  - `tacho-motor-B_Mask.gbs` — Máscara antisoldante inferior
  - `tacho-motor-F_SilkS.gto` — Serigrafía superior
  - `tacho-motor-B_SilkS.gbo` — Serigrafía inferior
  - `tacho-motor-Edge_Cuts.gm1` — Contorno de corte (`100 × 80 mm`)
  - `tacho-motor.drl` — Taladros CNC (Excellon métrico)
- **Vistas previas de inspección**:
  - `preview-pcb-completa.png` (ambas capas + serigrafía)
  - `preview-pcb-top.png` (solo cara superior + serigrafía)
  - `preview-pcb-bottom.png` (solo cara inferior)

## 2. Parámetros de diseño y verificación (DRC)

- **Dimensiones**: `100.0 mm × 80.0 mm` (entra en la tarifa mínima `<= 100×100 mm`).
- **Capas**: 2 capas (`F.Cu` / `B.Cu`), espesor estándar `1.6 mm`, cobre `1 oz`.
- **Ancho de pistas**: `0.70 mm` en alimentación/masa/CAN/bobina/relés (`0.40 mm` en pasos estrechos) y `0.38 mm` en señal.
- **Separación mínima verificada (DRC)**: **`0.272 mm`** (0 errores DRC, 0 redes abiertas, 0 solapamientos).
- **Taladros (`tacho-motor.drl`)**:
  - `0.40 mm`: 54 vías
  - `0.80 mm`: 66 taladros (resistencias 1/4W, condensadores cerámicos, `Q1`/`Q2`, `D2`, `DZ2..DZ5`)
  - `0.85 mm`: 2 taladros (`LED_PWR`)
  - `0.90 mm`: 8 taladros (`PC817`, `C1`, `C2`)
  - `1.00 mm`: 70 taladros (zocalos Nano, `MCP2515`, `MAX6675`, `EXP`, `JP_RLY`, `U_REG`, `J_BUCK`, `D1`, `D3`, `D4`, `R1`, `DZ1`)
  - `1.10 mm`: 2 taladros (`TVS1` `P6KE18A`)
  - `1.20 mm`: 2 taladros (`P_CANH`, `P_CANL`)
  - `1.30 mm`: 12 taladros (bornas de tornillo `KF301` paso `5.08 mm`)
  - `3.20 mm`: 4 taladros de montaje M3 en las esquinas (`4,4`, `96,4`, `4,76`, `96,76`)

## 3. Bornas del borde inferior (de izquierda a derecha)

| Borna | Pin | Etiqueta | Función |
| :---: | :-: | :---: | :--- |
| `J1` | 1 | `12VC` | `+12 V` constantes (con fusible externo) |
| `J1` | 2 | `12VK` | `+12 V` bajo llave / contacto (con fusible externo) |
| `J2` | 1 | `GND` | Masa del motor / chasis |
| `J2` | 2 | `BOB-` | Terminal `1 (-)` de la bobina de encendido |
| `J3` | 1 | `OILT` | Sensor temperatura aceite (varilla NTC) |
| `J3` | 2 | `OILP` | Sensor presión de aceite (VDO) |
| `J4` | 1 | `AUX1` | Entrada auxiliar `A2` protegida |
| `J4` | 2 | `AUX2` | Entrada auxiliar `A3` protegida |
| `J5` | 1 | `CANH` | Bus CAN High hacia el cuadro |
| `J5` | 2 | `CANL` | Bus CAN Low hacia el cuadro |
| `J6` | 1 | `RLY1` | Salida transistor `Q1` (al pin `85` del relé 1) |
| `J6` | 2 | `RLY2` | Salida transistor `Q2` (al pin `85` del relé 2) |
| `MAX6675` | — | `HEAD_K` | Borna azul propia del `MAX6675` mirando hacia el borde inferior |

## 4. Notas importantes de montaje

1. **Regulador `5 V` (`5V_REG` vs `BUCK_OPT`)**: Monta **solo uno** de los dos (están en paralelo): un regulador conmutado formato 7805 (`R-78E5.0-1.0` / `7805`) en `5V_REG`, **o** un módulo Buck (`MP1584` / `Mini360` ya ajustado a `5.00 V` antes de soldar) cableado al cabezal `BUCK_OPT`.
2. **Jumper `JP_RLY` (alimentación común de diodos flyback de relés)**:
   - Puente `2–3` (`12VK`): los relés 1 y 2 usan `+12 V` bajo llave (recomendado).
   - Puente `1–2` (`12VC`): usan `+12 V` constantes.
   - Conecta el pin `86` de los relés externos al mismo `+12 V` seleccionado.
3. **Orden de pines de los módulos**:
   - **`MCP2515`**: Verifica antes de soldar el cabezal de 7 pines que coincida con la serigrafía `V G C O I K N` (`VCC, GND, CS, SO, SI, SCK, INT`). Suelda dos puentes de cable corto desde la borna azul del `MCP2515` (`CANH`, `CANL`) a los pads `CH` y `CL` (`P_CANH`, `P_CANL`) situados justo debajo. Activa el jumper `120 Ω` (`J1`) del módulo `MCP2515`.
   - **`MAX6675`**: Verifica que los 5 pines coincidan con `G V K C O` (`GND, VCC, SCK, CS, SO`). Orienta el módulo hacia el borde inferior para que la borna azul del termopar K quede mirando hacia fuera (`HEAD_K`).
4. **Entradas `AUX1` y `AUX2`**: Las resistencias `PA1` y `PA2` (`RPU_A1`, `RPU_A2`) solo se sueldan si necesitas pull-up a `5 V` (por ejemplo, para un interruptor a masa o un sensor resistivo); déjalas sin soldar si vas a leer una señal `0–5 V`.
5. **Pines de expansión (`EXP`)**: Tienes `D8, D7, D6, A4, A5, A7, 5V, GND` disponibles en un cabezal de 8 pines junto al Arduino Nano.
