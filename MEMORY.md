# Memoria del proyecto tacho

Este archivo conserva preferencias, decisiones y contexto duradero para el proyecto **tacho** en Antigravity.

## Preferencias y entorno

- La comunicacion habitual con el usuario es en espanol.
- La carpeta compartida por Nextcloud para Antigravity es `D:\Nubifica.me\Privado\iA\Antigravity`, y este proyecto vive en `D:\Nubifica.me\Privado\iA\Antigravity\Tacho`.
- Esta ubicacion se reserva para configuracion (`AGENTS.md`), memoria (`MEMORY.md`), documentacion, especificaciones y entregables finales.
- Los temporales, clones Git, worktrees, dependencias y compilaciones deben realizarse en una carpeta local fuera de Nextcloud.
- El material historico de Arduino (sketches de 2021 y borradores previos) esta archivado en `antiguos/`.

## Contexto del proyecto (requisitos confirmados)

- **Vehiculo**: Volkswagen T2 clasica (motor trasero refrigerado por aire, referencia 1.6 en sketches previos).
- **Actuadores del cuadro (2 motores Switec X25.168)**:
  - **Motor 1 (principal central)**: Tacometro RPM, escala `0–6500` rpm (puede subir a `7000`, aunque invade la ventana del segundo motor).
  - **Motor 2 (ventana secundaria)**: Recorrido angular mucho menor que el de RPM.
- **Pantalla del cuadro**: Una **OLED** situada detras de la aguja fisica del segundo X25 para dibujar la escala dinamica y alternar entre:
  1. Temperatura de aceite (sensor resistivo en la varilla, usuario dispone de tabla resistencia vs temperatura).
  2. Presion de aceite.
  3. Temperatura de culata (CHT) mediante **termopar tipo K**.
- **Cableado disponible**: Manguera electrica de 7 conductores gruesos (tipo aire acondicionado, no trenzados) entre motor trasero y cuadro delantero.
- **Placas elegidas**: Arduino Nano en el motor trasero (disponible) y ESP32 en el cuadro delantero (con BLE opcional bajo demanda para configuracion).
- **Protocolo elegido**: **Bus CAN** sobre 2 hilos de la manguera (a baja/media velocidad, ej. 125 kbps, con terminacion de 120 ohm; posibilidad de sumar mas nodos en el futuro).
- **Sensor culata**: Termopar tipo K con modulo **MAX6675** (5 pines SPI: `VCC, GND, SCK, CS, SO`, 5 V nativo).
- **Sensores de aceite (temperatura varilla y presion)**: Sensores automotrices resistivos de 1 hilo a masa del bloque motor compatibles con relojes VDO (actualmente conectados a relojes analogicos VDO; pendiente confirmar si se dejan en paralelo o se desconectan).
- **Arduino conectado en COM3**: Verificado el `2026-12-01` con `TachoTempCombo2.ino` cargado (salida serie a 9600 bps).
- **Entregable PCB Nodo Motor (`v1.0`)**: Generado en `hardware/nodo-motor-pcb/` (`100 × 80 mm`, 2 capas, Gerbers RS-274X + Excellon `.drl` + `tacho-motor-gerbers.zip`, 0 errores DRC, separacion minima 0.272 mm). Incluye 12 bornas `5.08 mm` + `MAX6675` en borde inferior, `EXP` de 8 pines, `JP_RLY` (12V constante vs llave) y zocalo dual `R-78E5.0` / `BUCK_OPT`.
- **Requisitos pendientes de diseno por pasos**:
  1. Analisis de escenarios, protocolos y circuito + PCB del nodo motor *(completado)*.
  2. Protocolo de envio CAN concreto *(siguiente paso)*.
  3. Menus, pantallas OLED, control de motores X25 y posible BLE en el ESP32 del cuadro.
  4. Circuito de retencion de alimentacion para llevar las agujas a 0 al quitar el contacto.

## Registro de decisiones

| Fecha | Decision | Motivo |
|---|---|---|
| 2026-11-07 | Mantener una fuente unica de decisiones globales, trasladada de `CLAUDE.md` a `AGENTS.md` y `MEMORY.md`. | Disponer de una base comun para todos los proyectos y escritorios. |
| 2026-11-07 | Usar delegacion paralela para tareas independientes cuando este expresamente habilitada, con briefs autocontenidos y sin duplicar trabajo. | Mejorar la relacion entre coste, velocidad y calidad. |
| 2026-11-17 | Usar carpeta compartida en Nextcloud como archivo de configuracion, memoria y resultados finales. | Compartir contexto persistente entre escritorios mediante Nextcloud. |
| 2026-12-01 | Adaptar `AGENTS.md` y `MEMORY.md` desde la configuracion previa de Codex/ChatGPT y Claude a Antigravity para el proyecto `tacho`. | Usar las rutas, herramientas y convenciones nativas de Antigravity. |
| 2026-12-01 | Registrar requisitos reales del hardware en la VW T2 (2x X25 + OLED tras aguja secundaria + 4 sensores traseros + par de cables existente). | Establecer base para disenar arquitectura y protocolo paso a paso. |
