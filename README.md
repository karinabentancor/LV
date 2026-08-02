# LiveCue — base del proyecto (JUCE + CMake)

Esqueleto funcional: reproduce tracks con click, buscador de carpetas a la
izquierda, panel de edición mínima a la derecha (volumen, fade in/out, loop),
y selector de 3 densidades de visualización arriba (Compacta / Media / Grande).

No hace falta instalar JUCE a mano: CMake lo descarga solo la primera vez
(`FetchContent`), así que la primera build tarda unos minutos.

## Requisitos (Windows)

1. **Visual Studio 2022** (Community alcanza) con el workload
   **"Desarrollo de escritorio con C++"** instalado. JUCE necesita el
   compilador MSVC, no solo VS Code.
2. **CMake** — https://cmake.org/download (o `winget install Kitware.CMake`)
3. **Git** — https://git-scm.com/download/win (CMake lo usa para bajar JUCE)
4. En VS Code, instalar la extensión **CMake Tools** (Microsoft).

## Pasos

```bash
git clone <tu-repo-o-esta-carpeta>
cd LiveCue
```

1. Abrí la carpeta `LiveCue` en VS Code.
2. `Ctrl+Shift+P` → **CMake: Configure** → elegí el kit
   "Visual Studio 2022 Release - amd64" (o el que te ofrezca CMake Tools).
   La primera vez va a bajar JUCE desde GitHub — puede tardar varios minutos.
3. `Ctrl+Shift+P` → **CMake: Build**.
4. El ejecutable queda en `build/LiveCue_artefacts/Debug/LiveCue.exe`
   (o `Release/` según el kit elegido). Podés correrlo con
   **CMake: Run Without Debugging**.

## Cómo probar

- La carpeta que se explora por defecto es tu carpeta de **Música** de
  Windows (`Source/MainComponent.cpp`, variable `rootFolder` — cambiala
  si querés apuntar a otra carpeta fija, por ejemplo la de tus tracks
  de radio/eventos).
- Doble click en un archivo de audio del árbol de la izquierda → lo agrega
  como pad en la grilla central.
- Click en un pad → lo reproduce.
- El buscador de arriba del árbol filtra por nombre de archivo.

## Qué falta (próximos pasos sugeridos)

- Aplicar de verdad el fade in/out y el trim al reproducir (hoy los
  sliders están conectados solo el de volumen).
- Guardar/cargar "bancos" de pads (JSON o `ValueTree` de JUCE).
- Indicador visual de progreso de reproducción sobre el pad.
- Atajos de teclado para disparar pads sin mouse (clave para uso en vivo).
- Manejo de múltiples tracks sonando a la vez (mezcla), si lo necesitás.

## Estética

Los colores dark/neon del mockup (magenta `#ff2fd6`, cian `#00f0ff`,
lima `#c8ff00`, naranja `#ff7a1a`) ya están cableados en
`Colours2` dentro de `MainComponent.cpp` — es el lugar para seguir afinando
el look sin tocar la lógica de audio.
