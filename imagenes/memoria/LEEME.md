# Imágenes de la memoria

Carpeta para las figuras de `Memoria_Video_Codigo.md`. Nombres que ya están referenciados en la memoria:

| Archivo | Figura | Contenido | Estado |
| :--- | :--- | :--- | :--- |
| `esquema_electrico.png` | 3.2 | Esquema eléctrico completo (exportado de KiCad, versión 2 del PCB). | Falta |
| `pcb_kicad_layout.jpeg` | 3.3 | Diseño del PCB en KiCad (pistas). | Cargada (versión 1) |
| `pcb_kicad_3d_superior.jpeg` | 3.4 | Vista 3D de la cara superior. | Cargada (versión 1) |
| `pcb_kicad_3d_inferior.jpeg` | 3.5 | Vista 3D de la cara inferior. | Cargada (versión 1) |
| `diagrama_tareas.png` | 3.6 | Tareas del *firmware* y lo que intercambian. | Cargada |
| `statechart.png` | 3.7 | *Statechart* del horno. | Cargada |
| `build_analyzer.png` | 4.1 | Captura del Build Analyzer de la versión final. | Falta |

Las figuras 1.1, 2.1 y 3.1 están subidas como adjuntos de GitHub (`user-attachments`), no en esta carpeta.

Las figuras 3.6 y 3.7 se generan con Graphviz a partir de los archivos de `fuentes/`:

```
dot -Tpng -Gdpi=150 fuentes/diagrama_tareas.dot -o diagrama_tareas.png
dot -Tpng -Gdpi=150 fuentes/statechart.dot -o statechart.png
```

Pendientes de agregar (y referenciar en la memoria):

- Fotos del PCB fabricado y soldado (subsección 3.2.6).
- Imágenes de KiCad de la versión 2 del PCB (reemplazan a las de la versión 1).
