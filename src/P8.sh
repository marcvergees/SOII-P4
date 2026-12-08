mkdir -p out
{ uname -a; echo; nproc; echo; lscpu; echo; free -h; echo; gcc --version; } > out/sistema.txt
tail -n +2 XVPCA.csv | wc -l > out/files_dades.txt
make clean && make
./secuencial catalogo.csv XVPCA.csv > out/ref_secuencial.tsv

C="1:1 1:100 1:1000 2:1 2:10 2:100 2:1000 4:1 4:100 4:1000"
rm -f out/p8_paralelo_*.txt

for c in $C; do
    H=${c%:*}
    N=${c#*:}
    ./paralelo catalogo.csv XVPCA.csv $H $N | cmp -s out/ref_secuencial.tsv - && echo "H=$H N=$N OK" || echo "H=$H N=$N DIFERENT"
done > out/p8_verificacio.txt

for c in $C; do
    H=${c%:*}
    N=${c#*:}
    f=out/p8_paralelo_H${H}_N${N}.txt
    ./paralelo catalogo.csv XVPCA.csv $H $N > /dev/null
    for i in 1 2 3 4 5; do
        /usr/bin/time -a -o $f -f "%e %U %S %M" ./paralelo catalogo.csv XVPCA.csv $H $N > /dev/null
    done
done

{
    printf "H\tN\tREAL_MITJ\tREAL_DESV\tUSER_MITJ\tSYS_MITJ\tMAXRSS_KB\n"
    for c in $C; do
        H=${c%:*}
        N=${c#*:}
        awk -v H=$H -v N=$N '{s+=$1; q+=$1*$1; u+=$2; y+=$3; if($4>m)m=$4; n++} END{a=s/n; v=(q-n*a*a)/(n-1); if(v<0)v=0; printf "%s\t%s\t%.3f\t%.3f\t%.3f\t%.3f\t%d\n", H, N, a, sqrt(v), u/n, y/n, m}' out/p8_paralelo_H${H}_N${N}.txt
    done
} > out/p8_resum.tsv

cat out/p8_verificacio.txt
column -t -s$'\t' out/p8_resum.tsv