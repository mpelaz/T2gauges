# Configuracion de Antigravity — Proyecto tacho

Esta carpeta (`D:\Nubifica.me\Privado\iA\Antigravity\Tacho`) es la base compartida por Nextcloud para la configuracion, la memoria, la documentacion y los entregables duraderos del proyecto **tacho** (marcador para furgo clasica).

## Idioma y comunicacion

- Comunicarse con el usuario en espanol, salvo que solicite otro idioma.

## Modo de trabajo

- Ejecutar directamente el trabajo solicitado cuando sea razonable hacerlo en este hilo.
- Delegar o paralelizar tareas independientes mediante subagentes (`invoke_subagent`) solo cuando el usuario lo solicite expresamente, las instrucciones aplicables lo requieran o la tarea se beneficie claramente de aislar contexto.
- Cuando se delegue, elegir el nivel de modelo adecuado a la complejidad (`flash_lite` o `flash` para tareas mecanicas o de busqueda, `inherit` o `pro` para implementacion compleja) y preparar briefs autocontenidos con objetivo, archivos relevantes, alcance acotado y resultado esperado.
- Evitar delegar tareas triviales y evitar realizar el mismo trabajo en varios sitios.

## Estructura del proyecto y Nextcloud

- Mantener la memoria del proyecto en `MEMORY.md` y consultarla cuando sea pertinente para una tarea.
- Guardar en esta carpeta unicamente entregables finales, documentacion, especificaciones, esquemas y otros artefactos duraderos.
- No usar esta carpeta sincronizada por Nextcloud para archivos temporales, caches, dependencias (`node_modules`, entornos virtuales), compilaciones, salidas intermedias ni directorios de trabajo desechables.
- No clonar repositorios Git ni crear worktrees dentro de esta carpeta.
- Realizar clones, compilaciones y trabajo temporal en una ubicacion local fuera de Nextcloud; copiar aqui solo los resultados finales que deban conservarse o compartirse.
- Evitar sobrescribir material existente salvo peticion explicita del usuario.

## Alcance del proyecto tacho

- **Objetivo**: Disenar y montar un marcador / cuadro de instrumentos para la furgo clasica del usuario.
- **Nombre del proyecto**: `tacho`.

## Convenciones pendientes de definir

- Modelo de furgo, instalacion electrica y sensores disponibles.
- Tecnologias y stack (hardware, firmware, interfaz/software).
- Estilo de codigo y convenciones.
- Control de versiones con Git (ruta local de trabajo y repositorio).
- Testing y calidad.
- Despliegue / flasheo e infraestructura.
