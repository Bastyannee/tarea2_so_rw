#!/usr/bin/env python3
"""
Automatizacion de experimentos E1 y E2 (Tarea 2 SO - Lectores y Escritores).
Ejecuta ./rw (sin recompilar) 5 veces por configuracion, guarda resultados crudos
en CSV y genera tablas de promedios en CSV y LaTeX usando solo stdlib de Python 3.
"""

import argparse
import csv
import os
import re
import statistics
import subprocess
import sys
from pathlib import Path

REPLICAS_DEFAULT = 5

# Configuraciones de E1: (nombre, L, E, K, dur_lec_us, dur_esc_us)
CONFIGS_E1 = [
    ("C1_1L_1E", 1, 1, 20, 500, 500),
    ("C2_6L_2E", 6, 2, 100, 200, 500),
    ("C3_2L_6E", 2, 6, 100, 500, 200),
    ("C4_8L_8E_sin_pausa", 8, 8, 100, 0, 0),
    ("C5_8L_1E_inanicion", 8, 1, 200, 1000, 100),
]

# Configuraciones de E2: igual a E1 pero C4 usa K=10000 y todas llevan 'notraza'
CONFIGS_E2 = [
    ("C1_1L_1E", 1, 1, 20, 500, 500),
    ("C2_6L_2E", 6, 2, 100, 200, 500),
    ("C3_2L_6E", 2, 6, 100, 500, 200),
    ("C4_8L_8E_sin_pausa", 8, 8, 10000, 0, 0),
    ("C5_8L_1E_inanicion", 8, 1, 200, 1000, 100),
]

VARIANTES_E1 = [
    ("cond", "lectores"),
    ("cond", "escritores"),
    ("cond", "fifo"),
    ("atomic", "escritores"),
]

VARIANTES_E2 = [
    ("cond", "escritores"),
    ("atomic", "escritores"),
]

CLAVES_ESTABLES = [
    "version",
    "doble_version",
    "inconsistencias",
    "solapamientos",
    "max_lectoras_simultaneas",
    "tiempo_pared_s",
    "tiempo_creacion_hebras_s",
    "tiempo_cpu_s",
    "espera_lectura_prom_us",
    "espera_lectura_max_us",
    "espera_escritura_prom_us",
    "espera_escritura_max_us",
    "correcto",
    "politica_ok",
    "evidencia",
    "entradas_lectura",
    "entradas_escritura",
    "estadisticas_ok",
    "fallos_lectura_ocupado",
    "fallos_lectura_escritoras_esperando",
    "fallos_lectura_cas",
    "fallos_escritura_ocupado",
    "fallos_escritura_cas",
    "fallos_totales",
]

METRICAS_NUMERICAS = [
    "inconsistencias",
    "solapamientos",
    "max_lectoras_simultaneas",
    "tiempo_pared_s",
    "tiempo_creacion_hebras_s",
    "tiempo_cpu_s",
    "espera_lectura_prom_us",
    "espera_lectura_max_us",
    "espera_escritura_prom_us",
    "espera_escritura_max_us",
    "evidencia",
    "fallos_lectura_ocupado",
    "fallos_lectura_escritoras_esperando",
    "fallos_lectura_cas",
    "fallos_escritura_ocupado",
    "fallos_escritura_cas",
    "fallos_totales",
]

PAR_KV_RE = re.compile(r"([A-Za-z0-9_]+)=([^\s]+)")


def parsear_salida(salida: str) -> dict:
    """Extrae pares clave=valor tomando el primer token tras '='."""
    datos = {k: "" for k in CLAVES_ESTABLES}
    for match in PAR_KV_RE.finditer(salida):
        clave, valor = match.group(1), match.group(2)
        if clave in datos:
            datos[clave] = valor
    return datos


def ejecutar_caso(binario: Path, modo: str, politica: str, cfg: tuple,
                  notraza: bool, replica: int, experimento: str) -> dict:
    nombre_cfg, L, E, K, dur_lec, dur_esc = cfg
    cmd = [
        str(binario),
        modo,
        politica,
        str(L),
        str(E),
        str(K),
        str(dur_lec),
        str(dur_esc),
    ]
    if notraza:
        cmd.append("notraza")

    proc = subprocess.run(cmd, capture_output=True, text=True, check=False)
    datos = parsear_salida(proc.stdout)

    fila = {
        "experimento": experimento,
        "config": nombre_cfg,
        "modo": modo,
        "politica": politica,
        "notraza": "1" if notraza else "0",
        "L": L,
        "E": E,
        "K": K,
        "dur_lec_us": dur_lec,
        "dur_esc_us": dur_esc,
        "replica": replica,
        "returncode": proc.returncode,
        "stderr": proc.stderr.strip().replace("\n", " | "),
    }
    fila.update(datos)
    return fila


def a_float(valor: str):
    if valor in ("", "N/A"):
        return None
    try:
        return float(valor)
    except ValueError:
        return None


def resumir_filas(filas: list) -> list:
    grupos = {}
    for f in filas:
        clave = (
            f["experimento"],
            f["config"],
            f["modo"],
            f["politica"],
            f["L"],
            f["E"],
            f["K"],
            f["dur_lec_us"],
            f["dur_esc_us"],
        )
        grupos.setdefault(clave, []).append(f)

    resumen = []
    for clave, items in grupos.items():
        exp, cfg, modo, pol, L, E, K, dl, de = clave
        n_ok = sum(1 for x in items if x["returncode"] == 0)
        correctos = all(x["correcto"] == "SI" for x in items)
        politicas_ok = all(x["politica_ok"] in ("SI", "N/A", "") for x in items)

        fila_res = {
            "experimento": exp,
            "config": cfg,
            "modo": modo,
            "politica": pol,
            "L": L,
            "E": E,
            "K": K,
            "dur_lec_us": dl,
            "dur_esc_us": de,
            "replicas": len(items),
            "rc_ok": f"{n_ok}/{len(items)}",
            "todos_correcto": "SI" if correctos else "NO",
            "todos_politica_ok": "SI" if politicas_ok else "NO",
        }

        for m in METRICAS_NUMERICAS:
            vals = [v for x in items if (v := a_float(x[m])) is not None]
            if vals:
                prom = statistics.mean(vals)
                if m.endswith("_s"):
                    fila_res[f"{m}_prom"] = f"{prom:.6f}"
                elif m.endswith("_us"):
                    fila_res[f"{m}_prom"] = f"{prom:.3f}"
                else:
                    fila_res[f"{m}_prom"] = f"{prom:.2f}"
            else:
                fila_res[f"{m}_prom"] = "N/A"

        resumen.append(fila_res)
    return resumen


def guardar_csv(ruta: Path, filas: list):
    if not filas:
        return
    with ruta.open("w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(fh, fieldnames=list(filas[0].keys()))
        writer.writeheader()
        writer.writerows(filas)


def exportar_latex_e2(ruta: Path, resumen_e2: list):
    lineas = [
        "% Tabla generada automaticamente por scripts/run_benchmarks.py (E2)",
        "\\begin{table}[htbp]",
        "\\centering",
        "\\small",
        "\\begin{tabular}{llrrrrrr}",
        "\\hline",
        "Config & Modo & $T_{\\text{pared}}$ (s) & $T_{\\text{CPU}}$ (s) & "
        "Esp. Lec ($\\mu$s) & Esp. Esc ($\\mu$s) & Max Lec & Fallos Tot. \\\\",
        "\\hline",
    ]
    for r in resumen_e2:
        cfg_tex = r["config"].replace("_", "\\_")
        lineas.append(
            f"{cfg_tex} & {r['modo']} & {r['tiempo_pared_s_prom']} & "
            f"{r['tiempo_cpu_s_prom']} & {r['espera_lectura_prom_us_prom']} & "
            f"{r['espera_escritura_prom_us_prom']} & {r['max_lectoras_simultaneas_prom']} & "
            f"{r['fallos_totales_prom']} \\\\"
        )
    lineas.extend([
        "\\hline",
        "\\end{tabular}",
        "\\caption{Promedios de 5 ejecuciones en E2 (pol\\'itica \\texttt{escritores}, modo \\texttt{notraza}).}",
        "\\label{tab:resultados_e2}",
        "\\end{table}",
    ])
    ruta.write_text("\n".join(lineas) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description="Ejecuta benchmarks E1 y E2 sobre ./rw")
    parser.add_argument("--bin", default="./rw", help="Ruta al ejecutable rw (default: ./rw)")
    parser.add_argument("--out", default="resultados", help="Directorio de salida (default: resultados)")
    parser.add_argument("--replicas", type=int, default=REPLICAS_DEFAULT, help="Replicas por caso (default: 5)")
    args = parser.parse_args()

    binario = Path(args.bin)
    if not binario.exists():
        print(f"Error: no se encontro el ejecutable '{binario}'. Ejecuta 'make' primero.", file=sys.stderr)
        sys.exit(1)

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)

    filas_e1 = []
    errores = []

    print(f"=== Ejecutando E1 ({args.replicas} replicas por combinacion) ===")
    for cfg in CONFIGS_E1:
        for modo, politica in VARIANTES_E1:
            for rep in range(1, args.replicas + 1):
                fila = ejecutar_caso(binario, modo, politica, cfg, False, rep, "E1")
                filas_e1.append(fila)
                if fila["returncode"] != 0:
                    errores.append(fila)
                    print(f"[ALERTA E1] {cfg[0]} {modo} {politica} rep={rep} rc={fila['returncode']}")

    print(f"=== Ejecutando E2 ({args.replicas} replicas por combinacion, notraza) ===")
    filas_e2 = []
    for cfg in CONFIGS_E2:
        for modo, politica in VARIANTES_E2:
            for rep in range(1, args.replicas + 1):
                fila = ejecutar_caso(binario, modo, politica, cfg, True, rep, "E2")
                filas_e2.append(fila)
                if fila["returncode"] != 0:
                    errores.append(fila)
                    print(f"[ALERTA E2] {cfg[0]} {modo} {politica} rep={rep} rc={fila['returncode']}")

    resumen_e1 = resumir_filas(filas_e1)
    resumen_e2 = resumir_filas(filas_e2)

    guardar_csv(out_dir / "e1_crudo.csv", filas_e1)
    guardar_csv(out_dir / "e1_promedios.csv", resumen_e1)
    guardar_csv(out_dir / "e2_crudo.csv", filas_e2)
    guardar_csv(out_dir / "e2_promedios.csv", resumen_e2)
    exportar_latex_e2(out_dir / "tabla_e2.tex", resumen_e2)

    print(f"\nArchivos generados en '{out_dir}/':")
    print("  - e1_crudo.csv / e1_promedios.csv")
    print("  - e2_crudo.csv / e2_promedios.csv")
    print("  - tabla_e2.tex")

    if errores:
        print(f"\nATENCION: {len(errores)} ejecuciones terminaron con codigo != 0.", file=sys.stderr)
        sys.exit(2)

    print("\nTodas las ejecuciones finalizaron con codigo 0.")


if __name__ == "__main__":
    main()
