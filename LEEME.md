# Multiplugin - rack modular de mezcla de voces (VST3)

Propiedad de Keywyll.

## Compilar en GitHub
1. Crea un repositorio nuevo en GitHub (por ejemplo "rack44").
2. Sube TODO el contenido de esta carpeta, incluida la carpeta `assets` (las imagenes)
   y `.github/workflows/build.yml`.
   Si al subir desde la web no aparece la carpeta `.github`, usa "Add file > Create new file",
   escribe `.github/workflows/build.yml` como nombre y pega el contenido.
3. Abre la pestana Actions y espera a que termine "Compilar Multiplugin (Windows)".
4. Descarga el artefacto `Multiplugin-VST3-Windows` y descomprimelo.
5. Copia la carpeta `Multiplugin.vst3` en `C:\Program Files\Common Files\VST3`.
6. En FL Studio: Options > Manage plugins > Find installed plugins.

Si la compilacion sale en rojo, copia las lineas que digan "error" y pegalas en el chat.

## Uso
- Agregar: arrastra un modulo de la coleccion al rack (o doble clic).
- Reordenar: arrastra el modulo desde su placa con el nombre.
- Subir y bajar el rack: rueda del mouse, barra lateral o arrastrando el panel.
- Eliminar: arrastralo fuera del rack, o usa la X.
- Doble clic en una perilla: vuelve al valor inicial.
- La senal pasa de arriba hacia abajo.

## Modulos (29)
- Saturadores: Valvula, Cinta, Tubo Doble
- Ecualizadores: EQ Consola, EQ Seda, EQ Tubo, EQ Curva, EQ Dinamico
- Compresores: Comp Rayo, Comp Luz, Comp Bus, Comp Tubo, Comp Paralelo
- Voces: De-Esser, De-Esser Suave, Aire, Eter
- Limpieza: Reductor Ruido, Reductor Resp. (respiraciones), Filtro (paso alto / paso bajo)
- Microfonos: Microfono (5 modelos), Mic Tokio, Mic Viena, Mic Berlin, Mic Chicago
- Espacio y estereo: Reverb Salas, Delay, Doubler, Ensanchador

Los saturadores (Valvula, Cinta, Tubo Doble, EQ Tubo, Comp Tubo) agregan armonicos a proposito;
el resto de los modulos no agrega distorsion. Los microfonos son colores aproximados hechos con
ecualizacion y saturacion; no son mediciones de microfonos reales.

## Pruebas de audio (opcional)
    g++ -std=c++17 -O2 test/test_dsp.cpp -o t && ./t        (estabilidad)
    g++ -std=c++17 -O2 test/test_limpieza.cpp -o t && ./t   (ruido de fondo y distorsion)

## Imagenes
`python3 tools/make_assets.py` regenera los paneles y fichas nuevos y el fondo
(necesita pillow, numpy y scipy). El fondo original esta en `tools/originales/`.
