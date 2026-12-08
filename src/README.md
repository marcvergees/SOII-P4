# P4. Programació Concurrent

Anàlisi de les mesures de qualitat de l'aire de les estacions de Catalunya (XVPCA). Per a cada ID present al fitxer de mesures s'obté el mínim i el màxim (amb la data i l'hora), i el nombre de mesures presents i absents. Hi ha tres versions que produeixen exactament la mateixa sortida:

| Versió | Descripció |
|---|---|
| `secuencial` | Un sol fil recorre el fitxer de mesures una vegada. |
| `paralelo` | H fils treballadors llegeixen blocs de fins a N files del fitxer compartit (mutex de lectura) i actualitzen els resultats compartits (mutex d'escriptura de resultats). |
| `prodcons` | El fil principal és l'únic productor: llegeix blocs de fins a N files i els insereix en un búfer circular de B blocs protegit per un monitor; H fils consumidors els extreuen, els processen i actualitzen els resultats compartits (mutex d'escriptura de resultats). |

## Fitxers

| Fitxer | Contingut |
|---|---|
| `secuencial.c`, `paralelo.c`, `prodcons.c` | Funció `main` de cada versió (i, a les concurrents, la funció dels fils). |
| `register.c/.h` | Lectura del catàleg (`read_catalogo`), impressió de la taula TSV (`print_results`) i alliberament (`free_registers`). |
| `measures.c/.h` | Anàlisi d'una línia sense estat compartit (`parse_line`), actualització d'un registre amb mínims, màxims i desempats (`update_register`), descart de la capçalera (`skip_header`) i recorregut seqüencial (`read_measures`). |
| `utils.c/.h` | Constants (`MAX_LINE` = 512) i validacions: dates, valors numèrics i enters positius dels arguments. |
| `block.c/.h` | Bloc de fins a N línies (`Block`): reserva, alliberament i lectura de línies consecutives. |
| `reader.c/.h` | Lector compartit de `paralelo` (`Reader`): fitxer de mesures i mutex de lectura, amb les operacions `reader_init`, `reader_get_block` (llegeix un bloc de fins a N línies en exclusió mútua) i `reader_destroy`. |
| `results.c/.h` | Resultats compartits protegits per un mutex i processament d'un bloc (`process_block`). |
| `monitor.c/.h` | Monitor del búfer circular de `prodcons`: mutex, variables de condició `not_empty` i `not_full`, i operacions `init`, `put`, `get`, `close` i `destroy` (intercanvien punters a blocs, sense copiar les línies). |
| `tests/` | Fitxers de prova petits (vegeu més avall). |

## Compilació

```bash
make          # o "make all": compila secuencial, paralelo i prodcons
              # (-Wall -Wextra -O2 -std=gnu11, amb -pthread a les versions amb fils)
make debug    # recompila les tres versions amb les mateixes opcions i -g (Valgrind, Callgrind)
make clean    # elimina els binaris i els fitxers objecte
```

## Execució

```bash
./secuencial <catalogo> <mesures>
./paralelo   <catalogo> <mesures> <H> <N>
./prodcons   <catalogo> <mesures> <H> <N> <B>
```

- `H`: fils treballadors (`paralelo`) o consumidors, sense comptar el productor (`prodcons`).
- `N`: màxim de files de dades per bloc.
- `B`: capacitat del búfer de `prodcons`, en blocs.

`H`, `N` i `B` han de ser enters positius. Si el nombre d'arguments o algun valor no és correcte, es mostra el missatge d'ús per `stderr` i el programa acaba amb `EXIT_FAILURE`.

Exemples (amb `catalogo.csv` i `XVPCA_small.csv` a la mateixa carpeta):

```bash
./secuencial catalogo.csv XVPCA_small.csv
./paralelo   catalogo.csv XVPCA_small.csv 2 10
./prodcons   catalogo.csv XVPCA_small.csv 2 10 2
./secuencial catalogo.csv XVPCA.csv > resultat.tsv
```

## Sortida

Per `stdout`, en format TSV, amb la capçalera següent i una fila per cada ID amb almenys una fila de mesures, ordenada per ID:

```text
ID	CODI_EOI	MAGNITUD	UNIDAD	MIN	FECHA_MIN	HORA_MIN	MAX	FECHA_MAX	HORA_MAX	PRESENTES	AUSENTES
```

`MIN` i `MAX` s'imprimeixen amb `%.3f` i les hores amb dues xifres (`01` a `24`). Si un ID només té mesures absents, els extrems, les dates i les hores es mostren com a `NA`.

Els errors (arguments, obertura de fitxers, memòria o format de les dades) s'informen per `stderr` i el programa acaba amb `EXIT_FAILURE`. A `secuencial` s'indica el número de línia del fitxer (la capçalera és la línia 1). A les versions concurrents l'error de format s'informa sense número de línia i no s'imprimeix la taula.

## Proves

`tests/` conté un catàleg reduït (`catalogo_mini.csv`), un catàleg només amb capçalera (`catalogo_vacio.csv`, K = 0) i un fitxer de mesures mínim (`medidas_mini.csv`):

- `tests/validos/`: una sola mesura, zeros, negatius, empats de data i d'hora, hores absents intermèdies, un ID sense mesures presents, un fitxer només amb capçalera, etc.
- `tests/errores/`: fitxers malformats de mesures (`m_*`) i de catàleg (`c_*`). Han d'acabar amb `EXIT_FAILURE`.

```bash
./secuencial tests/catalogo_mini.csv tests/validos/v_ceros.csv
./secuencial tests/errores/c_id_duplicado.csv tests/medidas_mini.csv; echo $?

# Les versions concurrents han de coincidir amb la seqüencial
./secuencial catalogo.csv XVPCA_small.csv > ref.tsv
./paralelo   catalogo.csv XVPCA_small.csv 4 100   | diff - ref.tsv
./prodcons   catalogo.csv XVPCA_small.csv 4 100 1 | diff - ref.tsv
```

## Script de verificació i mesura

`exemple.sh` compila, comprova que `paralelo` i `prodcons` donen la mateixa sortida que `secuencial` i mesura totes les configuracions (una execució prèvia i diverses repeticions, amb mitjana, desviació i acceleració). Els resultats es guarden a `out/`.

```bash
./exemple.sh [catalogo] [mesures] [repeticions]   # per defecte: catalogo.csv XVPCA.csv 5
```
