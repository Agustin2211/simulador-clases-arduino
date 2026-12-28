# Etapa 1: base confiable

**Meta:** SimulIDE `238c167` compilado, instalable con `.deb` en Mint 22 y con circuitos de prueba de resultado conocido.
**Diseño:** `docs/diseno.md`. **Ejecución:** directa, sin pausas intermedias.

## Límites
- Linux de 64 bits, base Ubuntu 24.04, Qt 5. Sin internet para funcionar.
- No se cambia el motor de simulación. Si una prueba falla, se informa.

## Tareas
- [x] 1. Compilar el programa y el complemento AVR. Verificación: abre y muestra la ventana en español.
- [x] 2. Pruebas automáticas en `pruebas/`: 7 compuertas con su tabla completa; RS, JK, D y T; latch RS con NAND; contador de 4 bits; ATmega328 que hace parpadear un LED. Verificación: un comando las corre todas y falla si una da mal. Se comprueba también que un valor esperado falso haga fallar la prueba.
- [x] 3. Paquete `.deb` con `empaquetar/crear-deb.sh`: ícono, menú y apertura de `.sim2` con doble clic. Verificación: instalar, abrir un proyecto y desinstalar.
- [x] 4. Medir CPU y memoria con un circuito simple y con el ATmega328.

## Casos a cuidar
- Ruta con espacios y acentos al abrir un proyecto.
- Guardar y volver a abrir da el mismo circuito.
- Cierre inesperado: se recupera la copia de respaldo.
- Abrir un archivo dañado no cierra el programa.
- Usuario sin carpeta de configuración previa.
