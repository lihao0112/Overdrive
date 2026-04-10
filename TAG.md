# TAG

## Motor gráfico (visión general)
Flujo general:
1. El juego crea un renderer a través de la fábrica.
2. El renderer expone la interfaz `NeverMind`.
3. Los modelos se cargan vía la abstracción `Modelo`.
4. En la implementación propia (`miModelo`), la carga pasa por el gestor de recursos, que cachea recursos y evita duplicados.
5. Para el render con árbol de escena, cada nodo calcula su matriz global y manda dibujar su modelo con esa matriz.

Componentes clave:
- `src/fachada/NeverMind.hpp`: interfaz principal de render (dibujado 3D, HUD, skybox y control de ventana).
- `src/fachada/render.hpp` y `src/fachada/render.cpp`: implementación de `NeverMind` basada en raylib (inicialización de ventana, draw calls, HUD, skybox, etc.).
- `src/fachada/estructures/models/render.hpp`: interfaz abstracta `Modelo` para modelos 3D.
- `src/fachada/estructures/models/raylibRender.hpp`: implementación `raylibModelo` que envuelve `Model` de raylib.
- `src/fachada/estructures/models/miRender.hpp`: implementación `miModelo` que usa el gestor de recursos propio.

## Gestor de recursos (modelos, materiales, texturas)
- `src/fachada/estructures/models/gestor_de_recursos/resource_manager.hpp/.cpp` mantiene un cache por ruta de archivo con `weak_ptr`, evitando cargar el mismo modelo más de una vez.
- `src/fachada/estructures/models/gestor_de_recursos/resource/resource.hpp/.cpp` usa Assimp para leer la escena, construir mallas y materiales, y reutilizar texturas/materiales iguales.

### Tipos de recursos
- `Mesh`: geometría (vértices, índices, normales).
- `Material`: difuse, specular, ambient, shininess y textura asociada.
- `Texture`: imagen cargada desde disco (se comparte si se repite).

Rutas relevantes:
- `src/fachada/estructures/models/gestor_de_recursos/resource/Resource_Type/Mesh/MehsResource.hpp`
- `src/fachada/estructures/models/gestor_de_recursos/resource/Resource_Type/Material/MaterialResource.hpp`
- `src/fachada/estructures/models/gestor_de_recursos/resource/Resource_Type/Texture/TextureResource.hpp`

## Árbol de escena (flujo)
- Cada `Node` guarda un puntero a `Modelo` y sus transformaciones locales (traslación, rotación y escala).
- `update_Son_Matrix()` compone la matriz local y calcula la matriz global heredando de su padre.
- `renderTree()` actualiza matrices y recorre el árbol dibujando cada nodo.

Rutas clave:
- `src/fachada/arbol_de_escena/arbol_de_escena.hpp`
- `src/fachada/arbol_de_escena/arbol_de_escena.cpp`

El render se ejecuta así:
1. Se construye el árbol con `Node` y se asigna un `Modelo` a cada nodo.
2. Se actualizan transformaciones (`setTranslation`, `setRotation`, `setScale`).
3. `renderTree()` calcula matrices globales.
4. Cada nodo llama a `miRender::RenderModel(modelo, matrizGlobal, color)`.

## Enlace del árbol de escena con el juego
El enlace con el juego se hace a través del sistema de transformaciones:
1. `src/sys/transformsystem.cpp` sincroniza transformaciones entre componentes y nodos del árbol.
2. En `src/scenes/GameScene.cpp`, dentro de `GameScene::render()`, se llama a `sceneRoot->renderTree(*myRender)` si el renderer es `miRender`.
3. `renderTree()` recorre el árbol y dibuja cada nodo con su matriz global.
4. Si no hay árbol (o no se usa `miRender`), se recurre al renderizado clásico del `renderSystem`.

Rutas clave:
- `src/sys/transformsystem.cpp`
- `src/scenes/GameScene.cpp`
