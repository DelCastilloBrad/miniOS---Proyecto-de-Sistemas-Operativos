# miniOS - Arquitectura

## 1. Arquitectura general

miniOS es un sistema operativo educativo para la arquitectura x86 de 32 bits.

Utiliza:
- GRUB Multiboot como gestor de arranque (bootloader).
- C como lenguaje de programación principal.
- Assembly para la inicialización de bajo nivel.
- QEMU para la emulación del sistema.

## 2. Componentes principales

- Arranque (Boot) y Kernel: Renato
- Gestión de procesos y planificación de CPU: RupaRupa
- Hilos (Threads), sincronización y bloqueos mutuos (Deadlocks): Santiago
- Memoria, paginación, E/S y sistema de archivos: Winki

## 3. Comunicación

La Shell es responsable de interpretar los comandos e invocar las funciones públicas expuestas por cada módulo.

Los módulos no deben depender de los detalles de implementación privados de otros módulos.

## 4. Reglas de desarrollo

- Cada módulo debe proporcionar un archivo de cabecera (header).
- Las interfaces públicas deben estar documentadas.
- Todos los módulos deben compilarse utilizando el Makefile principal.
- Los cambios deben registrarse utilizando Git.
- La integración debe probarse diariamente.

## 5. Secuencia inicial de arranque

1. Inicia QEMU.
2. GRUB carga el kernel Multiboot.
3. Assembly inicializa la pila (stack).
4. Assembly llama a `kernel_main()`.
5. El kernel inicializa la terminal.
6. El kernel permanece activo.
