# T2gauges

Cuadro de instrumentos para una Volkswagen T2 clásica, actualmente en fase de prueba de los dos motores Switec X25/X27 con Arduino Nano.

## Prueba interactiva actual

El firmware mueve:

- Aguja principal: `0–7000 RPM` en `0–280°` (`0–840` pasos).
- Aguja secundaria: temperatura de aceite VDO `0–150 °C` en `0–120°` (`0–360` pasos), usando la geometría no lineal conservada del cuadro.

Después de cargar el programa, abre el monitor serie a `115200` bps y envía dos enteros separados por un espacio:

```text
3500 115
```

Las agujas se moverán a `3500 RPM` y `115 °C`. Los valores fuera de escala quedan limitados a `7000 RPM` y `150 °C`.

Después del reset, el motor de temperatura usa la misma aceleración del tacómetro con todos los retardos multiplicados por diez. Por tanto, durante las pruebas su movimiento mecánico es diez veces más lento.

El reset de arranque no hace cero al principio: parte de la posición aparcada, sube a `6500 RPM` y al máximo visible de `150 °C` sin tocar los topes superiores, y sólo entonces calibra el cero de ambas agujas contra sus topes mecánicos.

## PlatformIO y VS Code

La raíz de esta carpeta es un proyecto PlatformIO. La extensión recomendada está declarada en `.vscode/extensions.json` y la configuración usa el Core y Python integrados de PlatformIO.

Entornos disponibles:

- `nanoatmega328new`: Nano con bootloader nuevo, detectado y usado en COM3; es el entorno predeterminado.
- `nanoatmega328`: alternativa para Nano con bootloader antiguo.

Comandos:

```powershell
pio run
pio run --target upload --upload-port COM3
pio device monitor --port COM3 --baud 115200
```

La dependencia `SwitecX25` procede del repositorio original de Clearwater Software. Las compilaciones y bibliotecas descargadas se guardan bajo `%LOCALAPPDATA%/PlatformIO/T2gauges`, fuera de la carpeta sincronizada por Nextcloud.

## Verificación en hardware

El firmware fue compilado con PlatformIO Core 6.2.0, cargado y verificado en el Nano de `COM3` usando el bootloader nuevo. La prueba serie `3500 115` devolvió:

```text
Objetivo: RPM=3500 (pasos=420)  TEMP=115 C (pasos=252)
```

## Seguridad

Este firmware sólo posiciona agujas desde el terminal. No conectes todavía el terminal negativo de la bobina directamente al Nano. La captura real de RPM deberá pasar por el acondicionamiento y optoacoplador de la entrada `BOB-`.
