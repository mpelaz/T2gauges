# Evaluación del firmware histórico

Revisión realizada el 1 de diciembre de 2026. Estos sketches son material de referencia y no constituyen el firmware futuro del sistema Nano + CAN + ESP32.

## Firmware instalado en el Arduino de COM3

El Arduino conectado a `COM3` ejecuta `antiguos/TachoTempCombo2/TachoTempCombo2.ino` a `9600` bps.

La identificación se hizo comparando la salida real del puerto con las cadenas literales de los sketches. La captura repite:

```text
Loop Start RPM: 0.00
Calculando rpm_val: 0.00
RPM within range: 0.00
End of first loop
```

Sólo `TachoTempCombo2.ino` contiene conjuntamente esas cuatro cadenas.

Este archivo debe conservarse sin corregir como copia exacta del programa instalado. No es una base segura para el firmware nuevo: contiene asignaciones dentro de condiciones (`rev = 1`, `rev = 3`), una fórmula de RPM incorrecta, una rama para menos de 70 RPM inaccesible, variables compartidas con la interrupción sin el tratamiento adecuado y un desfase en el muestreo de temperatura.

## Archivos conservados

| Archivo | Utilidad restante |
|---|---|
| `TachoTempCombo2/TachoTempCombo2.ino` | Copia identificada del firmware cargado en COM3; conserva escalas, pines y calibración histórica. |
| `TachoTempCombo/TachoTempCombo.ino` | Versión anterior útil para reconstruir la evolución del cálculo de RPM y comparar la tabla del sensor. |
| `switec_serialcontrol/switec_serialcontrol.ino` | Prueba manual sencilla para verificar recorrido, sentido y cableado de un motor Switec. |
| `taho_demo1/taho_demo1.ino` | Generador de pulsos de banco; documenta la relación histórica aproximada de 33,3 Hz por cada 1000 RPM. |

## Material retirado tras consolidarlo

| Archivo | Motivo |
|---|---|
| `CB450_orig/CB450_orig.ino`, `Tachov01/Tachov01.ino`, `Tachov02/Tachov02.ino` | Código de motocicleta y derivados bloqueantes, con errores conocidos y sin correspondencia con la entrada actual desde bobina. |
| `bing-2motor_sample_2sensors/bing-2motor_sample_2sensors.ino` | Ejemplo genérico que mide durante un minuto y usa un DS18B20 ajeno al diseño actual. |
| `hall_demo01/hall_demo01.ino` | Demostración genérica de sensor Hall; el nodo diseñado recibe `BOB-` mediante acondicionamiento y optoacoplador. |
| `tacho_test1/tacho_test1.ino`, `temp_demo1`, `temp_sample.ino/temp_sample.ino.ino` | Pruebas parciales con termistores o pantallas que no corresponden a los sensores VDO y MAX6675 elegidos. |
| `Tacho iA/circuito.md`, `Tacho iA/tachoIa chatgpt.md` | Propuestas generadas duplicadas, con conflictos de pines y retención de alimentación sin dimensionar. Sus requisitos vigentes ya están en `MEMORY.md`. |
| `TachoTempCombo/ESP32-CAMserver.ino` | Servidor de cámara Wi-Fi sin relación con el cuadro de instrumentos. |

## Datos históricos que sí se reutilizarán

- Los X25/X27 se trataron como motores de `945` pasos para un recorrido de `315°`.
- El motor secundario histórico usó `360` pasos para unos `120°` y el orden de bobinas `11, 10, 9, 8` para invertir el giro.
- La escala dibujada del tacómetro relacionaba `0–7000 RPM` con `0–840` pasos, a razón de `120` pasos por cada `1000 RPM`.
- La tabla histórica del sensor de aceite convertía lecturas ADC crecientes `{67 ... 500}` a posiciones decrecientes `{312 ... 0}`. Debe recalibrarse con la tabla resistencia-temperatura real del sensor instalado y el circuito definitivo de entrada.
- El generador de banco usa `33, 66, 100, 133, 166, 200 Hz` como aproximación para `1000–6000 RPM`. La relación final dependerá del número real de pulsos de bobina por vuelta del motor VW.

## Criterio para el firmware nuevo

El software definitivo debe escribirse desde cero. Los archivos conservados sólo sirven para verificar hardware y recuperar medidas físicas; no se copiará su arquitectura bloqueante ni su cálculo de RPM. El siguiente entregable técnico es la especificación del protocolo CAN.
