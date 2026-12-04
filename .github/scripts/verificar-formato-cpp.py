#!/usr/bin/env python3
"""Comprueba clang-format exclusivamente en las líneas C++ modificadas de un PR."""

from __future__ import annotations

import difflib
import re
import subprocess
import sys
from pathlib import Path


PATRON_ARCHIVO = re.compile(r"^\+\+\+ b/(.+)$")
PATRON_HUNK = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@")


def ejecutar(comando: list[str], descripcion: str) -> str:
    """Ejecuta un comando y devuelve su salida estándar."""
    resultado = subprocess.run(comando, capture_output=True, text=True, encoding="utf-8", errors="replace")

    if resultado.returncode != 0:
        detalle = resultado.stderr.strip() or resultado.stdout.strip()
        raise RuntimeError(f"{descripcion}: {detalle}")

    return resultado.stdout


def obtener_lineas_modificadas(base: str, cabeza: str) -> dict[str, list[tuple[int, int]]]:
    """Obtiene los rangos de líneas añadidas o modificadas respecto a la base del PR."""
    merge_base = ejecutar(["git", "merge-base", base, cabeza], "No se pudo calcular el ancestro común").strip()
    diff = ejecutar(
        [
            "git",
            "-c",
            "core.quotepath=false",
            "diff",
            "--no-color",
            "--no-ext-diff",
            "--unified=0",
            merge_base,
            cabeza,
            "--",
            "*.cpp",
            "*.h",
        ],
        "No se pudo obtener el diff del PR",
    )

    cambios: dict[str, list[tuple[int, int]]] = {}
    archivo_actual: str | None = None

    for linea in diff.splitlines():
        coincidencia_archivo = PATRON_ARCHIVO.match(linea)

        if coincidencia_archivo:
            archivo_actual = coincidencia_archivo.group(1)
            if not archivo_actual.endswith((".cpp", ".h")):
                archivo_actual = None
            continue

        coincidencia_hunk = PATRON_HUNK.match(linea)

        if coincidencia_hunk and archivo_actual:
            inicio = int(coincidencia_hunk.group(1))
            cantidad = int(coincidencia_hunk.group(2) or "1")

            if cantidad > 0:
                cambios.setdefault(archivo_actual, []).append((inicio, inicio + cantidad - 1))

    return cambios


def compactar_rangos(rangos: list[tuple[int, int]]) -> list[tuple[int, int]]:
    """Combina rangos solapados o contiguos para reducir llamadas al formateador."""
    compactados: list[tuple[int, int]] = []

    for inicio, fin in sorted(rangos):
        if compactados and inicio <= compactados[-1][1] + 1:
            anterior_inicio, anterior_fin = compactados[-1]
            compactados[-1] = (anterior_inicio, max(anterior_fin, fin))
        else:
            compactados.append((inicio, fin))

    return compactados


def comprobar_formato(archivo: str, rangos: list[tuple[int, int]]) -> bool:
    """Comprueba el formato de los rangos indicados sin modificar el archivo."""
    if not Path(archivo).is_file():
        return True

    comando = ["clang-format", "--dry-run", "--Werror", "--style=file"]

    for inicio, fin in compactar_rangos(rangos):
        comando.extend(["--lines", f"{inicio}:{fin}"])

    comando.append(archivo)
    resultado = subprocess.run(comando, check=False)

    if resultado.returncode != 0:
        comando_formato = ["clang-format", "--style=file"]
        for inicio, fin in compactar_rangos(rangos):
            comando_formato.extend(["--lines", f"{inicio}:{fin}"])
        comando_formato.append(archivo)
        formateado = subprocess.run(
            comando_formato, capture_output=True, text=True, encoding="utf-8", errors="replace"
        )

        if formateado.returncode == 0:
            original = Path(archivo).read_text(encoding="utf-8").splitlines(keepends=True)
            corregido = formateado.stdout.splitlines(keepends=True)
            for linea in difflib.unified_diff(
                original, corregido, fromfile=archivo, tofile=f"{archivo} (clang-format)", n=2
            ):
                print(linea, end="")

        print(f"Formato incorrecto en {archivo}. Líneas comprobadas: {rangos}", file=sys.stderr)
        return False

    return True


def main() -> int:
    if len(sys.argv) != 3:
        print("Uso: verificar-formato-cpp.py <commit-base> <commit-cabeza>", file=sys.stderr)
        return 2

    try:
        cambios = obtener_lineas_modificadas(sys.argv[1], sys.argv[2])
    except RuntimeError as error:
        print(str(error), file=sys.stderr)
        return 2

    if not cambios:
        print("No hay líneas C++ añadidas o modificadas que comprobar.")
        return 0

    correcto = True

    for archivo, rangos in sorted(cambios.items()):
        if not comprobar_formato(archivo, rangos):
            correcto = False

    if not correcto:
        print(
            "La comprobación de clang-format ha fallado. "
            "Corrige las líneas indicadas antes de integrar el PR.",
            file=sys.stderr,
        )
        return 1

    print(f"clang-format correcto: {len(cambios)} archivo(s) C++ comprobado(s).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
