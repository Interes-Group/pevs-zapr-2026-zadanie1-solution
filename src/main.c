/*
 * PEVS ZAPR 2026 - Semestralny projekt 1
 * MISSION CONTROL - simulator vesmirnej vystavy
 *
 * Program sa spusta s pomenovanymi argumentmi, napriklad:
 *   ./bin/mission --crew 2 --days 3 --food 6 --oxygen 12 --non-interactive
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Vypise napovedu k programu. */
void print_help(void) {
    printf("Pomoc (Help) - MISSION CONTROL, simulator vesmirnej vystavy\n");
    printf("\n");
    printf("Pouzitie:\n");
    printf("  ./bin/mission --crew POCET --days POCET --food MNOZSTVO"
           " --oxygen MNOZSTVO [--solar-storm DEN] [--non-interactive]\n");
    printf("\n");
    printf("Povinne argumenty:\n");
    printf("  --crew POCET         pocet clenov posadky (1 az 100)\n");
    printf("  --days POCET         pocet planovanych dni misie (1 az 365)\n");
    printf("  --food MNOZSTVO      pociatocna zasoba jedla (0 az 1000000)\n");
    printf("  --oxygen MNOZSTVO    pociatocna zasoba kyslika (0 az 1000000)\n");
    printf("\n");
    printf("Volitelne argumenty:\n");
    printf("  --solar-storm DEN    den, kedy nastane slnecna burka (1 az pocet dni);\n");
    printf("                       bez hodnoty sa den vyberie nahodne\n");
    printf("  --non-interactive    simulacia prebieha bez otazok na pokracovanie\n");
    printf("  --help               zobrazi tuto napovedu\n");
    printf("\n");
    printf("Priklad:\n");
    printf("  ./bin/mission --crew 2 --days 3 --food 6 --oxygen 12\n");
}

/* Vypise uvodne informacie o misii. */
void print_header(int crew, int days, int storm_day, int non_interactive) {
    printf("====== RIADIACE STREDISKO ======\n");
    printf("Posadka: %d\n", crew);
    printf("Planovane dni: %d\n", days);
    if (storm_day == 0) {
        printf("Slnecna burka: nie\n");
    } else {
        printf("Slnecna burka: den %d\n", storm_day);
    }
    if (non_interactive == 1) {
        printf("Rezim: neinteraktivny\n");
    } else {
        printf("Rezim: interaktivny\n");
    }
    printf("--------------------------------\n");
}

/* Vypise denny report po uspesne dokoncenom dni. */
void print_day_report(int day, int days, int storm_today,
                      int food_used, int oxygen_used,
                      int food_left, int oxygen_left) {
    printf("DEN %d/%d\n", day, days);
    if (storm_today == 1) {
        printf("Slnecna burka: ano\n");
    } else {
        printf("Slnecna burka: nie\n");
    }
    printf("Spotrebovane jedlo: %d\n", food_used);
    printf("Spotrebovany kyslik: %d\n", oxygen_used);
    printf("Zostavajuce jedlo: %d\n", food_left);
    printf("Zostavajuci kyslik: %d\n", oxygen_left);
    printf("--------------------------------\n");
}

/*
 * Opita sa pouzivatela, ci ma pokracovat.
 * Vrati 1 = pokracovat, 0 = skoncit, -1 = koniec vstupu, 2 = neplatna odpoved.
 */
int ask_continue(void) {
    int first;
    int c;

    printf("Pokracovat na dalsi den? [y/n]: ");
    fflush(stdout);

    first = getchar();
    if (first == EOF) {
        printf("\n");
        return -1;
    }

    /* Zvysok riadku preskocime, aby nezostal vo vstupe. */
    c = first;
    while (c != '\n' && c != EOF) {
        c = getchar();
    }
    printf("\n");

    if (first == 'y' || first == 'Y') {
        return 1;
    }
    if (first == 'n' || first == 'N') {
        return 0;
    }

    printf("Neplatna odpoved. Zadajte 'y' alebo 'n'.\n");
    return 2;
}

/* Vypise zaverecnu statistiku misie. status: 0 = uspech, 1 = stop, 2 = zlyhanie */
void print_summary(int status, int completed_days, int days,
                   int food_start, int food_left,
                   int oxygen_start, int oxygen_left) {
    printf("================================\n");
    printf("SUHRN MISIE\n");
    if (status == 0) {
        printf("Stav: USPESNE DOKONCENA\n");
    } else if (status == 1) {
        printf("Stav: PREDCASNE UKONCENA POSADKOU\n");
    } else {
        printf("Stav: ZLYHANIE - NEDOSTATOK ZASOB\n");
    }
    printf("Dokoncene dni: %d/%d\n", completed_days, days);
    printf("Uspesnost: %.2f%%\n", completed_days * 100.0 / days);
    printf("Jedlo: %d na zaciatku, %d spotrebovane, %d zostava\n",
           food_start, food_start - food_left, food_left);
    printf("Kyslik: %d na zaciatku, %d spotrebovane, %d zostava\n",
           oxygen_start, oxygen_start - oxygen_left, oxygen_left);
    printf("================================\n");
}

/* Skontroluje, ci boli zadane vsetky povinne argumenty. */
int check_required(int crew_set, int days_set, int food_set, int oxygen_set) {
    if (crew_set == 0) {
        printf("CHYBA: Chyba povinny argument --crew.\n");
        return 0;
    }
    if (days_set == 0) {
        printf("CHYBA: Chyba povinny argument --days.\n");
        return 0;
    }
    if (food_set == 0) {
        printf("CHYBA: Chyba povinny argument --food.\n");
        return 0;
    }
    if (oxygen_set == 0) {
        printf("CHYBA: Chyba povinny argument --oxygen.\n");
        return 0;
    }
    return 1;
}

/*
 * Vyberie den slnecnej burky.
 * Vrati 0 = ziadna burka, -2 = chyba, inak cislo dna.
 */
int resolve_storm(int storm_day, int days) {
    if (storm_day == 0) {
        return 0;
    }
    if (storm_day == -1) {
        /* Pevny seed, aby bol vystup pri rovnakych argumentoch rovnaky. */
        srand(2026);
        return rand() % days + 1;
    }
    if (storm_day > days) {
        printf("CHYBA: Slnecna burka je zadana na den %d,"
               " ale misia trva len %d dni.\n", storm_day, days);
        return -2;
    }
    return storm_day;
}

/* Odsimuluje celu misiu a vypise denne reporty aj zaverecnu statistiku. */
void run_mission(int crew, int days, int food, int oxygen,
                 int storm_day, int non_interactive) {
    int food_left;
    int oxygen_left;
    int completed_days;
    int day;
    int storm_today;
    int food_need;
    int oxygen_need;
    int failed;
    int stopped;
    int answer;
    int status;

    food_left = food;
    oxygen_left = oxygen;
    completed_days = 0;
    failed = 0;
    stopped = 0;

    print_header(crew, days, storm_day, non_interactive);

    for (day = 1; day <= days; day++) {
        storm_today = 0;
        if (day == storm_day) {
            storm_today = 1;
        }

        food_need = crew;
        oxygen_need = crew * 2;
        if (storm_today == 1) {
            oxygen_need = crew * 4;
        }

        /* Kontrola zasob pred zaciatkom dna. */
        if (food_left < food_need || oxygen_left < oxygen_need) {
            printf("DEN %d/%d\n", day, days);
            printf("CHYBA: Posadka nedokaze dokoncit den %d, chyba zasoby.\n", day);
            if (food_left < food_need) {
                printf("Chybajuce jedlo: %d\n", food_need - food_left);
            }
            if (oxygen_left < oxygen_need) {
                printf("Chybajuci kyslik: %d\n", oxygen_need - oxygen_left);
            }
            failed = 1;
            break;
        }

        food_left = food_left - food_need;
        oxygen_left = oxygen_left - oxygen_need;
        completed_days = completed_days + 1;

        print_day_report(day, days, storm_today,
                         food_need, oxygen_need, food_left, oxygen_left);

        /* Po poslednom dni sa uz nepytame. */
        if (day < days && non_interactive == 0) {
            do {
                answer = ask_continue();
            } while (answer == 2);

            if (answer != 1) {
                stopped = 1;
                break;
            }
        }
    }

    if (failed == 1) {
        status = 2;
    } else if (stopped == 1) {
        status = 1;
    } else {
        status = 0;
    }

    print_summary(status, completed_days, days,
                  food, food_left, oxygen, oxygen_left);
}

int main(int argc, char *argv[]) {
    int crew = 0;
    int days = 0;
    int food = 0;
    int oxygen = 0;
    int storm_day = 0;
    int non_interactive = 0;

    int crew_set = 0;
    int days_set = 0;
    int food_set = 0;
    int oxygen_set = 0;
    int storm_set = 0;
    int non_interactive_set = 0;

    int value;
    int length;
    int i;

    /* Bez argumentov zobrazime napovedu. */
    if (argc <= 1) {
        print_help();
        return 0;
    }

    /* --help ma prednost pred ostatnymi argumentmi. */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            print_help();
            return 0;
        }
    }

    /* Spracovanie argumentov. */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--crew") == 0) {
            if (crew_set == 1) {
                printf("CHYBA: Argument --crew bol zadany viackrat.\n");
                return 1;
            }
            if (i + 1 >= argc) {
                printf("CHYBA: Argument --crew nema hodnotu.\n");
                return 1;
            }

            value = -1;
            length = 0;
            while (argv[i + 1][length] >= '0' && argv[i + 1][length] <= '9') {
                length++;
            }
            if (argv[i + 1][length] == '\0' && length > 0 && length <= 7) {
                value = atoi(argv[i + 1]);
            }
            if (value < 1 || value > 100) {
                printf("CHYBA: Argument --crew ma neplatnu hodnotu '%s'."
                       " Ocakava sa cele cislo od 1 po 100.\n", argv[i + 1]);
                return 1;
            }

            crew = value;
            crew_set = 1;
            i++;

        } else if (strcmp(argv[i], "--days") == 0) {
            if (days_set == 1) {
                printf("CHYBA: Argument --days bol zadany viackrat.\n");
                return 1;
            }
            if (i + 1 >= argc) {
                printf("CHYBA: Argument --days nema hodnotu.\n");
                return 1;
            }

            value = -1;
            length = 0;
            while (argv[i + 1][length] >= '0' && argv[i + 1][length] <= '9') {
                length++;
            }
            if (argv[i + 1][length] == '\0' && length > 0 && length <= 7) {
                value = atoi(argv[i + 1]);
            }
            if (value < 1 || value > 365) {
                printf("CHYBA: Argument --days ma neplatnu hodnotu '%s'."
                       " Ocakava sa cele cislo od 1 po 365.\n", argv[i + 1]);
                return 1;
            }

            days = value;
            days_set = 1;
            i++;

        } else if (strcmp(argv[i], "--food") == 0) {
            if (food_set == 1) {
                printf("CHYBA: Argument --food bol zadany viackrat.\n");
                return 1;
            }
            if (i + 1 >= argc) {
                printf("CHYBA: Argument --food nema hodnotu.\n");
                return 1;
            }

            value = -1;
            length = 0;
            while (argv[i + 1][length] >= '0' && argv[i + 1][length] <= '9') {
                length++;
            }
            if (argv[i + 1][length] == '\0' && length > 0 && length <= 7) {
                value = atoi(argv[i + 1]);
            }
            if (value < 0 || value > 1000000) {
                printf("CHYBA: Argument --food ma neplatnu hodnotu '%s'."
                       " Ocakava sa cele cislo od 0 po 1000000.\n", argv[i + 1]);
                return 1;
            }

            food = value;
            food_set = 1;
            i++;

        } else if (strcmp(argv[i], "--oxygen") == 0) {
            if (oxygen_set == 1) {
                printf("CHYBA: Argument --oxygen bol zadany viackrat.\n");
                return 1;
            }
            if (i + 1 >= argc) {
                printf("CHYBA: Argument --oxygen nema hodnotu.\n");
                return 1;
            }

            value = -1;
            length = 0;
            while (argv[i + 1][length] >= '0' && argv[i + 1][length] <= '9') {
                length++;
            }
            if (argv[i + 1][length] == '\0' && length > 0 && length <= 7) {
                value = atoi(argv[i + 1]);
            }
            if (value < 0 || value > 1000000) {
                printf("CHYBA: Argument --oxygen ma neplatnu hodnotu '%s'."
                       " Ocakava sa cele cislo od 0 po 1000000.\n", argv[i + 1]);
                return 1;
            }

            oxygen = value;
            oxygen_set = 1;
            i++;

        } else if (strcmp(argv[i], "--solar-storm") == 0) {
            if (storm_set == 1) {
                printf("CHYBA: Argument --solar-storm bol zadany viackrat.\n");
                return 1;
            }
            storm_set = 1;

            /* Hodnota je volitelna. Ak dalsi argument nie je prepinac, berieme ho ako den. */
            if (i + 1 < argc && !(argv[i + 1][0] == '-' && argv[i + 1][1] == '-')) {
                value = -1;
                length = 0;
                while (argv[i + 1][length] >= '0' && argv[i + 1][length] <= '9') {
                    length++;
                }
                if (argv[i + 1][length] == '\0' && length > 0 && length <= 7) {
                    value = atoi(argv[i + 1]);
                }
                if (value < 1 || value > 365) {
                    printf("CHYBA: Argument --solar-storm ma neplatnu hodnotu '%s'."
                           " Ocakava sa cele cislo od 1 po 365.\n", argv[i + 1]);
                    return 1;
                }
                storm_day = value;
                i++;
            } else {
                /* Bez hodnoty - den burky sa vyberie nahodne. */
                storm_day = -1;
            }

        } else if (strcmp(argv[i], "--non-interactive") == 0) {
            if (non_interactive_set == 1) {
                printf("CHYBA: Argument --non-interactive bol zadany viackrat.\n");
                return 1;
            }
            non_interactive = 1;
            non_interactive_set = 1;

        } else {
            printf("CHYBA: Neznamy argument '%s'. Pouzite --help pre napovedu.\n", argv[i]);
            return 1;
        }
    }

    if (check_required(crew_set, days_set, food_set, oxygen_set) == 0) {
        return 1;
    }

    storm_day = resolve_storm(storm_day, days);
    if (storm_day == -2) {
        return 1;
    }

    run_mission(crew, days, food, oxygen, storm_day, non_interactive);

    return 0;
}
