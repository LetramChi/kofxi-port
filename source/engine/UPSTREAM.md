# Motor: DreamRecomp con los cambios de KOF XI

Esta carpeta es el motor que compila el port: [DreamRecomp](README.md) (licencia GPL-2.0, ver
`LICENSE`) con los cambios de KOF XI ya integrados en el código.

Hasta la versión 9.8 el proyecto guardaba DreamRecomp sin tocar en `third_party/dream-recomp` y le
aplicaba 122 parches al compilar (`recomp/patches`). En la 9.8 se consolidaron: los archivos
modificados viven aquí directamente y el build ya no copia ni parchea nada.

Historial, en `docs/historial/`:

- `parches/`: la serie original de parches (0001 a 0122), con el nombre de cada cambio. Ya no se
  aplica; sirve para saber cuándo y por qué cambió cada archivo.
- `motor-vs-dreamrecomp-original.diff`: diferencia completa entre este motor y el DreamRecomp
  original que usaba el proyecto. Aplicada al revés (`patch -R -p1`) sobre esta carpeta, devuelve
  el original; sirve para comparar con una versión nueva de DreamRecomp si algún día se quiere
  incorporar.

Archivos modificados respecto del original: 41 (audio, render, runtime y el emisor del traductor).
Cualquier cambio nuevo se hace directamente aquí.
