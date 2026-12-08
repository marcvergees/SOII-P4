#!/bin/bash
# =============================================================================
# Script de verificació i mesura de les tres versions (protocol de mesura, P8-P12)
#
# Ús (des de la carpeta src/, a la MV, sense executar res més alhora):
#     ./exemple.sh [catalogo] [mesures] [repeticions]
# Per defecte: catalogo.csv XVPCA.csv 5
#
# Passos:
#   1. Registra el sistema (CPU lògiques, memòria, SO i compilador).
#   2. Compila amb el Makefile (-Wall -Wextra -O2 -std=gnu11).
#   3. Genera la sortida de referència del seqüencial i el mesura.
#   4. paralelo: per a cada configuració (H, N), verifica la sortida i la mesura.
#   5. Tria N per a prodcons (menor temps amb H=2, regla del 5 %).
#   6. prodcons: per a cada configuració (H, B), verifica la sortida i la mesura.
#   7. Comprova presents + absents = 24 x files (total i per ID) i els empats.
#   8. Calcula la taula final amb mitjana, desviació, CPU, memòria i acceleració.
#
# Cada mesura: una execució prèvia no comptabilitzada i REP repeticions amb
# /usr/bin/time, sempre amb la sortida a /dev/null. Els resultats es guarden a out/.
# =============================================================================

set -u
export LC_ALL=C   # Punt decimal i ordenació independents de l'idioma del sistema

cd "$(dirname "$0")" || exit 1

CAT=${1:-catalogo.csv}
DATA=${2:-XVPCA.csv}
REP=${3:-5}
TIME_BIN=${TIME_BIN:-/usr/bin/time}   # GNU time (necessari per a -f i -o)

# Configuracions de l'enunciat
PAR_CONFIGS="1:1 1:100 1:1000 2:1 2:10 2:100 2:1000 4:1 4:100 4:1000"  # H:N de paralelo
PC_H="1 2 4"     # Consumidors de prodcons
PC_B="1 4 16"    # Capacitat del búfer (B=16 és opcional)

OUT=out
REF=$OUT/ref_secuencial.tsv
TMP=$OUT/tmp_sortida.tsv
VERIF=$OUT/verificacio.txt
RESUM=$OUT/resum.tsv
COMPR=$OUT/comprovacions.txt

ERRORS=0   # Nombre de comprovacions que han fallat

# --- Comprovacions prèvies ---------------------------------------------------
for f in "$CAT" "$DATA"; do
    if [ ! -r "$f" ]; then
        echo "Error: no es pot llegir '$f'" >&2
        exit 1
    fi
done
if ! [ "$REP" -ge 3 ] 2>/dev/null; then
    echo "Error: calen almenys 3 repeticions" >&2
    exit 1
fi
if ! "$TIME_BIN" -f "%e" -o /dev/null true 2>/dev/null; then
    echo "Error: cal GNU time a '$TIME_BIN'" >&2
    exit 1
fi

mkdir -p "$OUT"
rm -f "$OUT"/temps_*.txt "$VERIF" "$RESUM" "$COMPR"

# --- Funcions ----------------------------------------------------------------

# verifica ETIQUETA COMANDA...: executa la comanda i compara la seva sortida
# amb la del seqüencial. Escriu OK o DIFERENT (i el codi de sortida) a $VERIF.
verifica() {
    local label=$1
    shift
    "$@" > "$TMP"
    local rc=$?
    if [ $rc -eq 0 ] && diff -q "$REF" "$TMP" > /dev/null; then
        echo "$label OK" >> "$VERIF"
    else
        echo "$label DIFERENT (codi=$rc)" >> "$VERIF"
        ERRORS=$((ERRORS + 1))
    fi
}

# mesura FITXER COMANDA...: una execució prèvia no comptabilitzada i REP
# repeticions. Cada línia del fitxer: real user sys maxRSS(KB).
mesura() {
    local f=$1
    shift
    "$@" > /dev/null
    for i in $(seq "$REP"); do
        "$TIME_BIN" -a -o "$f" -f "%e %U %S %M" "$@" > /dev/null
    done
}

# resum VERSIO H N B FITXER: afegeix a $RESUM la mitjana i la desviació
# estàndard mostral (n-1) del temps real, la mitjana d'user i sys, la CPU
# utilitzada ((user+sys)/real) i la memòria màxima (MaxRSS).
resum() {
    awk -v v="$1" -v h="$2" -v n="$3" -v b="$4" '
        NF == 4 && $1 ~ /^[0-9.]+$/ {        # Ignora línies que no siguin mesures
            k++; r[k] = $1; s += $1; u += $2; y += $3
            if ($4 > m) m = $4
        }
        END {
            a = s / k
            for (i = 1; i <= k; i++) d += (r[i] - a) ^ 2
            sd = (k > 1) ? sqrt(d / (k - 1)) : 0
            printf "%s\t%s\t%s\t%s\t%.3f\t%.3f\t%.3f\t%.3f\t%.2f\t%d\t%d\n",
                   v, h, n, b, a, sd, u / k, y / k, (u + y) / k / a, m, k
        }' "$5" >> "$RESUM"
}

# --- 1. Sistema --------------------------------------------------------------
echo "[1/8] Registrant el sistema..." >&2
{
    echo "== Data";            date
    echo; echo "== Sistema";   uname -a; cat /etc/os-release 2>/dev/null | head -n 2
    echo; echo "== CPU lògiques"; nproc
    echo; echo "== CPU";       lscpu 2>/dev/null
    echo; echo "== Memòria";   free -h 2>/dev/null
    echo; echo "== Compilador"; gcc --version | head -n 1
} > "$OUT/sistema.txt" 2>&1

# --- 2. Compilació -----------------------------------------------------------
echo "[2/8] Compilant..." >&2
make clean > /dev/null
if ! make > "$OUT/compilacio.txt" 2>&1; then
    echo "Error: la compilació ha fallat (vegeu $OUT/compilacio.txt)" >&2
    exit 1
fi
AVISOS=$(grep -c -i "warning" "$OUT/compilacio.txt")

# --- 3. Seqüencial: referència i mesura --------------------------------------
echo "[3/8] Seqüencial..." >&2
if ! ./secuencial "$CAT" "$DATA" > "$REF"; then
    echo "Error: el seqüencial ha fallat" >&2
    exit 1
fi
FILES=$(tail -n +2 "$DATA" | wc -l | tr -d ' ')

printf "VERSIO\tH\tN\tB\tREAL_MITJ\tREAL_DESV\tUSER_MITJ\tSYS_MITJ\tCPU\tMAXRSS_KB\tREPS\n" > "$RESUM"
mesura "$OUT/temps_secuencial.txt" ./secuencial "$CAT" "$DATA"
resum secuencial - - - "$OUT/temps_secuencial.txt"

# --- 4. paralelo: verificació i mesura de cada configuració -------------------
echo "[4/8] paralelo..." >&2
for c in $PAR_CONFIGS; do
    H=${c%:*}
    N=${c#*:}
    echo "      H=$H N=$N" >&2
    verifica "paralelo H=$H N=$N" ./paralelo "$CAT" "$DATA" "$H" "$N"
    f="$OUT/temps_paralelo_H${H}_N${N}.txt"
    mesura "$f" ./paralelo "$CAT" "$DATA" "$H" "$N"
    resum paralelo "$H" "$N" - "$f"
done

# --- 5. Tria de N per a prodcons ----------------------------------------------
# Menor temps mitjà amb H=2; si altres N no el superen en més d'un 5 %,
# es tria el menor N entre ells.
NB=$(awk -F'\t' '
    $1 == "paralelo" && $2 == 2 { n[++k] = $3; t[k] = $5; if (min == "" || $5 < min) min = $5 }
    END {
        best = ""
        for (i = 1; i <= k; i++)
            if (t[i] <= 1.05 * min && (best == "" || n[i] + 0 < best + 0)) best = n[i]
        print best
    }' "$RESUM")
echo "[5/8] N triada per a prodcons: $NB" >&2

# --- 6. prodcons: verificació i mesura de cada configuració -------------------
echo "[6/8] prodcons..." >&2
for B in $PC_B; do
    for H in $PC_H; do
        echo "      H=$H N=$NB B=$B" >&2
        verifica "prodcons H=$H N=$NB B=$B" ./prodcons "$CAT" "$DATA" "$H" "$NB" "$B"
        f="$OUT/temps_prodcons_H${H}_B${B}.txt"
        mesura "$f" ./prodcons "$CAT" "$DATA" "$H" "$NB" "$B"
        resum prodcons "$H" "$NB" "$B" "$f"
    done
done

# --- 7. Comprovacions de correcció --------------------------------------------
echo "[7/8] Comprovacions..." >&2
{
    echo "== Compilació: $AVISOS avisos"
    echo

    # Total: presents + absents de tots els IDs = 24 x files de dades
    echo "== Presents + absents (total)"
    awk -F'\t' -v files="$FILES" '
        NR > 1 { s += $11 + $12 }
        END {
            printf "Files de dades: %d  24 x files: %d  Presents + absents: %d  -> %s\n",
                   files, 24 * files, s, (s == 24 * files) ? "OK" : "ERROR"
        }' "$REF"

    # Per ID: presents + absents = 24 x (files d'aquell ID al fitxer de mesures)
    echo
    echo "== Presents + absents (per ID)"
    awk -F'[,\t]' '
        FNR == 1 { next }                            # Capçaleres
        NR == FNR { files[$1]++; next }              # Fitxer de mesures: files per ID
        { ids++; if ($11 + $12 != 24 * files[$1]) { mal++; print "ID " $1 " ERROR" } }
        END { printf "%d IDs comprovats, %d amb errors -> %s\n", ids, mal, mal ? "ERROR" : "OK" }
    ' "$DATA" "$REF"

    # Empats: els extrems no depenen de l'ordre d'execució. Fitxers amb empats
    # de data i d'hora, i el fitxer complet, amb diverses execucions concurrents.
    echo
    echo "== Empats (diverses execucions concurrents)"
    for t in tests/validos/v_empate_fechas.csv tests/validos/v_empate_horas.csv; do
        ./secuencial tests/catalogo_mini.csv "$t" > "$TMP.ref"
        for i in 1 2 3 4 5; do
            for cmd in "./paralelo tests/catalogo_mini.csv $t 4 1" \
                       "./prodcons tests/catalogo_mini.csv $t 4 1 1"; do
                if $cmd | diff -q "$TMP.ref" - > /dev/null; then
                    echo "$cmd OK"
                else
                    echo "$cmd DIFERENT"
                fi
            done
        done
    done
    rm -f "$TMP.ref"
    for i in 1 2 3; do
        for cmd in "./paralelo $CAT $DATA 4 1" "./prodcons $CAT $DATA 4 $NB 1"; do
            if $cmd | diff -q "$REF" - > /dev/null; then
                echo "$cmd OK"
            else
                echo "$cmd DIFERENT"
            fi
        done
    done
} > "$COMPR"
rm -f "$TMP"

FALLADES=$(grep -c -E "ERROR|DIFERENT" "$COMPR")
ERRORS=$((ERRORS + FALLADES))

# --- 8. Taula final amb l'acceleració -----------------------------------------
echo "[8/8] Acceleració..." >&2
awk -F'\t' -v OFS='\t' '
    NR == 1 { print $0, "S"; next }
    $1 == "secuencial" { ts = $5 }
    { printf "%s\t%.2f\n", $0, ts / $5 }
' "$RESUM" > "$RESUM.tmp" && mv "$RESUM.tmp" "$RESUM"

# --- Resum per pantalla -------------------------------------------------------
echo
echo "Sistema: $OUT/sistema.txt  (CPU lògiques: $(nproc 2>/dev/null))"
echo "Files de dades: $FILES   N triada: $NB   Repeticions: $REP"
echo
cat "$VERIF"
echo
cat "$COMPR"
echo
column -t -s $'\t' "$RESUM"
echo
if [ $ERRORS -eq 0 ]; then
    echo "Totes les comprovacions són correctes."
    exit 0
else
    echo "Hi ha $ERRORS comprovacions que han fallat." >&2
    exit 1
fi
