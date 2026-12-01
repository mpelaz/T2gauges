# T2gauges

Cuadro de instrumentos para una Volkswagen T2 clásica con dos motores Switec X25/X27 controlados por Arduino Nano.

## Firmware actual: RPM y temperatura de aceite

La rama `como_rpm_oiltemp_v1` controla:

- Aguja principal: `0–7000 RPM` en `0–280°` (`0–840` pasos).
- Aguja secundaria: temperatura de aceite VDO `0–150 °C` en `0–120°` (`0–360` pasos), usando la geometría histórica no lineal del cuadro.
- D2: flancos acondicionados por el optoacoplador conectado a `BOB-`.
- A0: divisor resistivo del emisor VDO de un hilo a masa.

La bobina de un motor de cuatro cilindros con distribuidor produce dos pulsos por vuelta de cigüeñal. La ausencia de pulsos durante 1,5 segundos se interpreta como motor apagado y ordena cero a ambas agujas.

El X25 de temperatura utiliza una tabla de aceleración diez veces más lenta que la de RPM. No es sólo filtrado de datos: su velocidad mecánica también queda limitada a una décima parte.

## Reset inicial abreviado

El arranque presupone que el apagado anterior dejó las agujas en cero. No golpea el tope al principio: barre simultáneamente hasta `6500 RPM` y `150 °C`, y después ejecuta una única puesta a cero contra los topes.

Para que el retorno al apagar llegue a completarse, el Nano y los X25 deben conservar alimentación durante el movimiento. El software no puede mover las agujas después de perder físicamente los 5 V; el circuito de retención sigue siendo un requisito de hardware.

## Calibración VDO

La tabla ADC de `0–140 °C` procede del firmware histórico del cuadro. El punto de `150 °C` prolonga el último tramo de esa curva. Debe comprobarse con el emisor y el divisor definitivos antes de considerar la lectura calibrada.

La documentación oficial VDO para instrumentación de aceite de motor especifica sensores resistivos y escalas hasta `150 °C`. La conversión ADC concreta depende también de la resistencia del divisor instalado.

El firmware detecta circuito abierto o cortocircuito extremos y lleva la aguja a `150 °C` para que el fallo sea visible.

## PlatformIO y VS Code

La raíz de esta carpeta es un proyecto PlatformIO. La extensión recomendada está declarada en `.vscode/extensions.json` y la configuración usa el Core y Python integrados de PlatformIO.

Entornos disponibles:

- `nanoatmega328new`: Nano con bootloader nuevo detectado en COM3; entorno predeterminado.
- `nanoatmega328`: alternativa para Nano con bootloader antiguo.

```powershell
pio run
pio run --target upload --upload-port COM3
pio device monitor --port COM3 --baud 115200
```

Las compilaciones y bibliotecas se guardan bajo `%LOCALAPPDATA%/PlatformIO/T2gauges`, fuera de Nextcloud.

## Seguridad y validación pendiente

- No conectar el terminal negativo de la bobina directamente al Nano.
- La señal real debe pasar por el acondicionamiento y optoacoplador de `BOB-`.
- Confirmar el divisor de A0 antes de validar grados reales.
- Verificar que la reserva de alimentación permite aparcar ambas agujas.
- La rama anterior `combo_test_serial` sí fue probada en COM3; esta versión debe compilarse y probarse en banco antes de conectarla a la bobina real.
