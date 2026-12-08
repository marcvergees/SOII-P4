cat << 'EOF' > /tmp/run_p10.sh
#!/bin/bash
make clean && make
if [ ! -f out/ref_secuencial.tsv ]; then
    ./secuencial catalogo.csv XVPCA.csv > out/ref_secuencial.tsv
fi

NB=1000
C="1:1 2:1 4:1 1:4 2:4 4:4 1:16 2:16 4:16"
rm -f out/p10_prodcons_*.txt
echo "$NB" > out/p10_N_triada.txt

for c in $C; do
    H=${c%:*}
    B=${c#*:}
    if ./prodcons catalogo.csv XVPCA.csv "$H" "$NB" "$B" | cmp -s out/ref_secuencial.tsv -; then
        echo "H=$H N=$NB B=$B OK"
    else
        echo "H=$H N=$NB B=$B DIFERENT"
    fi
done > out/p10_verificacio.txt

for c in $C; do
    H=${c%:*}
    B=${c#*:}
    f="out/p10_prodcons_H${H}_B${B}.txt"
    ./prodcons catalogo.csv XVPCA.csv "$H" "$NB" "$B" > /dev/null
    for i in 1 2 3 4 5; do
        /usr/bin/time -a -o "$f" -f "%e %U %S %M" ./prodcons catalogo.csv XVPCA.csv "$H" "$NB" "$B" > /dev/null
    done
done

{
    printf "H\tN\tB\tREAL_MITJ\tREAL_DESV\tUSER_MITJ\tSYS_MITJ\tMAXRSS_KB\n"
    for c in $C; do
        H=${c%:*}
        B=${c#*:}
        awk -v H="$H" -v N="$NB" -v B="$B" '
        {
            s += $1
            q += $1 * $1
            u += $2
            y += $3
            if ($4 > m) m = $4
            n++
        }
        END {
            a = s / n
            v = (q - n * a * a) / (n - 1)
            if (v < 0) v = 0
            printf "%s\t%s\t%s\t%.3f\t%.3f\t%.3f\t%.3f\t%d\n", H, N, B, a, sqrt(v), u/n, y/n, m
        }' "out/p10_prodcons_H${H}_B${B}.txt"
    done
} > out/p10_resum.tsv

cat out/p10_verificacio.txt
column -t -s$'\t' out/p10_resum.tsv
EOF
bash /tmp/run_p10.sh