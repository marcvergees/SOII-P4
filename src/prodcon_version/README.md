# Pràctica 4: Projecte de Programació Concurrent (Sistemes Operatius 2)
## Versió Productor–Consumidor (`prodcons`)

Aquesta versió analitza les mesures de qualitat de l'aire de les estacions de Catalunya amb el paradigma productor–consumidor: el fil principal (únic productor) llegeix el fitxer de mesures en blocs de fins a N files i els insereix en un búfer circular de B blocs, protegit per un monitor, d'on H fils consumidors els extreuen per processar-los. Parteix del catàleg d'estacions/magnituds (`catalogo.csv`) i els fitxers de mesures (`XVPCA.csv` / `XVPCA_small.csv`). La sortida és idèntica a la de la versió seqüencial.

---

### 1. Estructura Modular del Codi

El codi està dissenyat de manera modular dividit en capçaleres (`.h`) i fitxers d'implementació (`.c`):

* **`prodcons.c`**: Punt d'entrada del programa (`main`). Valida els arguments (H, N i B enters positius), carrega el catàleg, obre el fitxer de mesures, crea els H fils consumidors, actua com a productor llegint els blocs i inserint-los al búfer, tanca el monitor en acabar la lectura, espera els consumidors, imprimeix els resultats i allibera tots els recursos.
* **`register.h` / `register.c`**: Gestiona l'estructura `Register`, la càrrega dinàmica del catàleg a memòria (`read_catalogo`), la impressió dels resultats en format TSV segons l'especificació (`print_results`) i l'alliberament de la memòria (`free_registers`).
* **`measures.h` / `measures.c`**: Gestiona l'estructura `Measure`. Descarta la capçalera (`skip_header`), analitza una línia sense estat compartit (`parse_line`) i actualitza el registre d'un ID amb els mínims, màxims, desempats (per data més antiga o hora menor) i el recompte de mesures presents i absents (`update_register`).
* **`block.h` / `block.c`**: Bloc privat de fins a N línies (`Block`): reserva (`block_alloc`), alliberament (`block_free`) i lectura de fins a N línies consecutives del fitxer (`read_block`).
* **`results.h` / `results.c`**: Resultats compartits protegits per un mutex (`Results`): inicialització, actualització d'una fila dins la secció crítica (`results_update`), destrucció i processament d'un bloc complet (`process_block`).
* **`monitor.h` / `monitor.c`**: Monitor del búfer circular de B blocs (`Monitor`), protegit per un mutex i dues variables de condició (`not_empty` per als consumidors i `not_full` per al productor). Ofereix inicialització (`monitor_init`), inserció (`monitor_put`), extracció (`monitor_get`), tancament (`monitor_close`) i destrucció (`monitor_destroy`). La inserció i l'extracció intercanvien punters a blocs, sense copiar les línies.
* **`utils.h` / `utils.c`**: Constants del sistema (`MAX_LINE`, límits de camps per CSV) i funcions d'utilitat i validació: dates `AAAA-MM-DD` (`is_valid_date`), números (`parse_value`) i enters positius per als arguments (`parse_positive_int`).

---

### 2. Instruccions de Compilació

El projecte disposa d'un `Makefile`:

```bash
# Compilació estàndard optimitzada (-Wall -Wextra -O2 -std=gnu11 -pthread)
make
# o bé
make all

# Recompilació amb símbols de depuració (-g) per a Valgrind, Callgrind o GDB
make debug

# Neteja de binaris generats i fitxers objecte (*.o)
make clean
```

---

### 3. Instruccions d'Execució

El binari rep cinc paràmetres obligatoris: el fitxer del catàleg, el fitxer de mesures, el nombre de fils consumidors `H` (sense comptar el fil principal productor), el nombre màxim de files `N` per bloc i la capacitat `B` del búfer circular, expressada en blocs. `H`, `N` i `B` han de ser enters positius.

```bash
./prodcons <catalogo.csv> <dataset.csv> <H> <N> <B>
```

#### Exemples d'execució:

1. **Joc de proves petit (`XVPCA_small.csv`) amb 2 consumidors, blocs de 10 files i búfer de 2 blocs**:
   ```bash
   ./prodcons ../catalogo.csv ../XVPCA_small.csv 2 10 2
   ```
   *(També es pot executar directament amb `make run`).*

2. **Joc de dades complet (`XVPCA.csv`) redirigint a fitxer**:
   ```bash
   ./prodcons ../catalogo.csv ../XVPCA.csv 4 100 4 > resultat.tsv
   ```

---

### 4. Proves

El directori `../tests/` conté fitxers mínims amb un catàleg reduït (`catalogo_mini.csv`) i un catàleg només amb capçalera (`catalogo_vacio.csv`, K = 0):

* **`validos/`**: casos correctes (una mesura, zeros, negatius, empats, hores absents, ID sense mesures, només capçalera...). La sortida ha de coincidir amb la de `secuencial`.
* **`errores/`**: fitxers malformats (`m_*` de mesures, `c_*` de catàleg). El programa informa de l'error per `stderr` (a les mesures, sense número de línia) i acaba amb `EXIT_FAILURE`.

```bash
./prodcons ../tests/catalogo_mini.csv ../tests/validos/v_ceros.csv 2 10 2
./prodcons ../tests/catalogo_mini.csv ../tests/errores/m_valor_infinito.csv 2 10 2; echo $?
```

---

### 5. Format de Sortida

La sortida s'emet per la sortida estàndard (`stdout`) en format **TSV** (valors separats per tabuladors), ordenada per `ID`, mostrant exclusivament els IDs presents al fitxer de mesures:

```text
ID	CODI_EOI	MAGNITUD	UNIDAD	MIN	FECHA_MIN	HORA_MIN	MAX	FECHA_MAX	HORA_MAX	PRESENTES	AUSENTES
```

* Els valors `MIN` i `MAX` s'imprimeixen amb precisió `%.3f`.
* Les hores s'imprimeixen amb etiqueta de dues xifres (`%02d`, de 01 a 24).
* Si un ID només disposa de mesures absents, els camps extrems i temporals es representen amb `NA`.
