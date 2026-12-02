# T2gauges

Cuadro de instrumentos para una Volkswagen T2 clásica con dos motores Switec X25/X27 controlados por Arduino Nano.

## Firmware actual: RPM y temperatura de aceite

La rama `como_rpm_oiltemp_v1` controla:

- Aguja principal: `0–7000 RPM` en `0–280°` (`0–840` pasos).
- Aguja secundaria: temperatura de aceite VDO `0–150 °C` en `0–120°` (`0–360` pasos), usando la geometría histórica no lineal del cuadro.
- D2: flancos acondicionados por el optoacoplador conectado a `BOB-`.
- A0: divisor resistivo del emisor VDO de un hilo a masa.
- A1: medida del positivo constante de batería.
- A2: detección analógica del positivo bajo contacto.
- D3: retención de alimentación, activa en nivel alto.
- D12: LED naranja desde `5500 RPM`.
- D13: LED rojo desde `6000 RPM`.

La bobina de un motor de cuatro cilindros con distribuidor produce dos pulsos por vuelta de cigüeñal. El periodo se procesa en cuanto llega un pulso nuevo, sin esperar una ventana fija de 20 ms. Si desaparecen los pulsos, un timeout adaptativo de cuatro periodos, limitado entre `250–750 ms`, lleva sólo el tacómetro a cero: la temperatura continúa visible mientras haya contacto. Las dos agujas se aparcan únicamente cuando desaparece `12VK`.

El tacómetro admite eléctricamente hasta `12000 RPM` para conservar margen sobre su escala de `7000 RPM`. Un salto imposible necesita confirmación en el pulso siguiente, de modo que un rebote aislado no llega a la aguja pero un cambio real brusco sólo pierde un periodo. El filtrado trabaja exclusivamente sobre muestras nuevas: aplica `7/8` de los cambios grandes y `1/2` cerca del objetivo, con una banda mecánica de dos pasos para evitar temblor. No se repite el mismo filtrado varias veces entre pulsos.

Durante el funcionamiento normal, el X25 principal usa una tabla rápida propia que alcanza un paso cada `500 µs`. El movimiento teórico de `800` a `6000 RPM` ante un salto completo es de unos `384 ms`; en el vehículo la consigna cambia progresivamente con las RPM reales. El reset de arranque conserva la velocidad estándar ya validada. Las lecturas ADC atienden ambos motores entre conversiones y los diagnósticos serie periódicos quedan desactivados para no introducir pausas en el tren de pasos.

Después del reset inicial, el X25 de temperatura utiliza una tabla de aceleración diez veces más lenta que la de RPM. No es sólo filtrado de datos: durante el funcionamiento normal su velocidad mecánica también queda limitada a una décima parte.

Los LED tienen histéresis para evitar parpadeos: naranja `ON 5500 / OFF 5300 RPM` y rojo `ON 6000 / OFF 5800 RPM`. Por encima de 6000 permanecen encendidos ambos.

## Reset inicial abreviado

El arranque presupone que el apagado anterior dejó las agujas en cero y no golpea los topes al principio. Conserva la secuencia y velocidad validadas en banco: lleva primero el tacómetro hasta `6500 RPM`, después la temperatura hasta el máximo visible de `150 °C`, sin tocar los topes superiores, y finalmente calibra el cero de ambas agujas contra sus topes. La relación de velocidad 10:1 se activa después de terminar este reset.

## Contacto, retención y consumo en reposo

El Nano no debe quedar alimentado permanentemente. La solución prevista es un interruptor electrónico de lado alto entre `12VC` y el regulador de 5 V:

1. Un MOSFET P de automoción queda normalmente apagado mediante una resistencia de puerta a `12VC`.
2. `12VK` activa un transistor que baja la puerta y enciende el regulador al dar contacto.
3. D3 activa un segundo transistor en paralelo y conserva la alimentación mientras se aparcan las agujas.
4. Cuando A2 confirma contacto ausente durante 100 ms, el firmware ordena ambas agujas a cero.
5. Cuando ambos X25 terminan —o tras un límite de 6 segundos— D3 pasa a nivel bajo y el MOSFET corta completamente el Nano y el regulador.
6. Si vuelve el contacto durante el aparcado, el apagado se cancela.

El divisor permanente de batería propuesto es `470 kΩ / 100 kΩ`: consume aproximadamente `21 µA` a 12 V y `25 µA` a 14,4 V. A1 necesita un condensador de `100 nF` a masa, situado junto al Nano, porque la impedancia equivalente es alta. Debe añadirse protección contra transitorios; el divisor por sí solo no soporta un *load dump*.

El divisor de contacto propuesto es `100 kΩ / 33 kΩ`. Sólo consume corriente con el contacto puesto —unos `108 µA` a 14,4 V— y permite aplicar histéresis: contacto presente por encima de 8 V y ausente por debajo de 4 V.

Con el MOSFET apagado, el consumo permanente queda limitado principalmente al divisor de batería y a fugas de los semiconductores. Dejar el Nano encendido o dormido no es la opción prevista: la placa completa incluye elementos que impiden alcanzar el consumo ultrabajo del microcontrolador desnudo.

## Tensión de batería

El firmware muestra `Vbat` por el puerto serie y la filtra lentamente. El dato queda disponible para futuros sensores alimentados desde batería.

El emisor VDO actual debe alimentarse desde los 5 V regulados y medirse con la misma referencia ADC; así es una medida ratiométrica y, en principio, no necesita compensación por tensión de batería. No se aplicará ninguna corrección automática hasta conocer el circuito real de cada sensor.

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
- Construir y verificar la etapa MOSFET de retención antes de probar el apagado real.
- Añadir resistencia limitadora a cada LED externo (`330–680 Ω`, según brillo y LED).
- La rama anterior `combo_test_serial` sí fue probada en COM3; esta versión debe compilarse y probarse en banco antes de conectarla a la bobina real.
- La curva rápida de `500 µs/paso` compila correctamente, pero debe validarse con la aguja física observando que no pierda pasos en barridos repetidos y cambios de dirección. Si los pierde, el último escalón debe aumentarse antes de usarlo en el vehículo.
