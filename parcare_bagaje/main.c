#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct LocParcare {
    int id;
    int esteVIP;            // 1 = loc VIP, 0 = loc Standard
    int ocupat;             // 1 = ocupat, 0 = liber
    char numarMasina[20];
    char numeOaspete[30];
    int oaspeteVIP;         // 1 = VIP, 0 = Normal
    struct LocParcare *next;
} LocParcare;

typedef struct MasinaUrgenta {
    char numarMasina[20];
    char numeOaspete[30];
    struct MasinaUrgenta *next;
} MasinaUrgenta;

typedef struct Bagaj {
    int camera;
    char descriere[40];
    int prioritate;         // 1 = VIP, 2 = Urgent/Fragil, 3 = Standard
    struct Bagaj *next;
} Bagaj;

typedef struct {
    Bagaj *prim;
    Bagaj *ultim;
} Coada;

typedef struct Majordom {
    int id;
    int bagajeLivrate;
    struct Majordom *next;
} Majordom;

void afiseazaTitlu(const char *titlu) {
    printf("\n====================================================================\n");
    printf("  %s\n", titlu);
    printf("====================================================================\n");
}

/* ==========================================
   3. PARCAREA DE AFARĂ DE URGENȚĂ (Stivă)
   ========================================== */

void pushUrgenta(MasinaUrgenta **varf, char *nr, char *nume) {
    MasinaUrgenta *nou = (MasinaUrgenta*)malloc(sizeof(MasinaUrgenta));
    strcpy(nou->numarMasina, nr);
    strcpy(nou->numeOaspete, nume);
    nou->next = *varf;
    *varf = nou;
}

MasinaUrgenta* popUrgenta(MasinaUrgenta **varf) {
    if (*varf == NULL) return NULL;
    MasinaUrgenta *temp = *varf;
    *varf = (*varf)->next;
    return temp;
}

void afiseazaUrgenta(MasinaUrgenta *varf) {
    afiseazaTitlu("PARCARE DE AFARA DE URGENTA (STIVA - LIFO)");
    if (varf == NULL) {
        printf("  (Nicio masina in parcarea de afara)\n");
        return;
    }
    printf("+-----+----------------------+-----------------+\n");
    printf("| Poz | Oaspete              | Nr. Masina      |\n");
    printf("+-----+----------------------+-----------------+\n");
    int poz = 1;
    for (MasinaUrgenta *p = varf; p != NULL; p = p->next) {
        printf("| %-3d | %-20s | %-15s |\n", poz++, p->numeOaspete, p->numarMasina);
    }
    printf("+-----+----------------------+-----------------+\n");
}

/* ==========================================
   4. PARCAREA SUBTERANĂ (Listă Simplă)
   ========================================== */

LocParcare* adaugaLoc(LocParcare *head, int id, int esteVIP) {
    LocParcare *nou = (LocParcare*)malloc(sizeof(LocParcare));
    nou->id = id;
    nou->esteVIP = esteVIP;
    nou->ocupat = 0;
    nou->oaspeteVIP = 0;
    strcpy(nou->numarMasina, "-");
    strcpy(nou->numeOaspete, "-");
    nou->next = NULL;

    if (head == NULL) return nou;

    LocParcare *temp = head;
    while (temp->next != NULL) temp = temp->next;
    temp->next = nou;
    return head;
}

LocParcare* creeazaParcare(int nrVIP, int nrStandard) {
    LocParcare *head = NULL;
    int id = 1;
    for (int i = 0; i < nrVIP; i++)      head = adaugaLoc(head, id++, 1);
    for (int i = 0; i < nrStandard; i++) head = adaugaLoc(head, id++, 0);
    return head;
}

int existaVIPInParcare(LocParcare *head) {
    for (LocParcare *p = head; p != NULL; p = p->next) {
        if (p->ocupat && p->oaspeteVIP) return 1;
    }
    return 0;
}

void ocupaLoc(LocParcare *loc, char *nr, char *nume, int esteVIP) {
    loc->ocupat = 1;
    loc->oaspeteVIP = esteVIP;
    strcpy(loc->numarMasina, nr);
    strcpy(loc->numeOaspete, nume);
}

void elibereazaLoc(LocParcare *loc) {
    loc->ocupat = 0;
    loc->oaspeteVIP = 0;
    strcpy(loc->numarMasina, "-");
    strcpy(loc->numeOaspete, "-");
}

void parcheazaMasina(LocParcare *head, MasinaUrgenta **urgenta, char *nr, char *nume, int esteVIP) {
    LocParcare *p;

    if (esteVIP) {
        // 1. Loc VIP liber
        for (p = head; p != NULL; p = p->next) {
            if (p->esteVIP && !p->ocupat) {
                ocupaLoc(p, nr, nume, 1);
                printf("  %-14s | %-15s (%s) -> Loc VIP #%d\n", "[VIP]", nume, nr, p->id);
                return;
            }
        }

        // 2. Loc VIP ocupat de un oaspete Normal (din upgrade) -> îl relocăm
        for (p = head; p != NULL; p = p->next) {
            if (p->esteVIP && p->ocupat && !p->oaspeteVIP) {
                LocParcare *stdLiber = NULL;
                for (LocParcare *q = head; q != NULL; q = q->next) {
                    if (!q->esteVIP && !q->ocupat) {
                        stdLiber = q;
                        break;
                    }
                }
                if (stdLiber != NULL) {
                    ocupaLoc(stdLiber, p->numarMasina, p->numeOaspete, 0);
                    printf("  %-14s | %-15s mutat: VIP #%d -> STD #%d\n",
                           "[RELOCARE]", p->numeOaspete, p->id, stdLiber->id);
                } else {
                    pushUrgenta(urgenta, p->numarMasina, p->numeOaspete);
                    printf("  %-14s | %-15s mutat: VIP #%d -> AFARA\n",
                           "[URGENTA]", p->numeOaspete, p->id);
                }
                ocupaLoc(p, nr, nume, 1);
                printf("  %-14s | %-15s (%s) -> Loc VIP #%d\n", "[VIP]", nume, nr, p->id);
                return;
            }
        }

        // 3. Toate locurile VIP sunt pline cu VIP -> căutăm loc Standard liber
        for (p = head; p != NULL; p = p->next) {
            if (!p->esteVIP && !p->ocupat) {
                ocupaLoc(p, nr, nume, 1);
                printf("  %-14s | %-15s (%s) -> Loc STD #%d\n", "[VIP-EXTINS]", nume, nr, p->id);
                return;
            }
        }

        // 4. PROTOCOL DE URGENȚĂ: Eliberăm imediat 2 locuri Standard ocupate de Normali
        int eliberate = 0;
        LocParcare *primulLocEliberat = NULL;
        printf("  %-14s | Prea multi VIP -> se elibereaza 2 locuri STD:\n", "[ALERTA VIP]");

        for (p = head; p != NULL && eliberate < 2; p = p->next) {
            if (!p->esteVIP && p->ocupat && !p->oaspeteVIP) {
                pushUrgenta(urgenta, p->numarMasina, p->numeOaspete);
                printf("  %-14s |   -> %-15s mutat: STD #%d -> AFARA\n",
                       "", p->numeOaspete, p->id);
                elibereazaLoc(p);
                if (primulLocEliberat == NULL) primulLocEliberat = p;
                eliberate++;
            }
        }

        if (primulLocEliberat != NULL) {
            ocupaLoc(primulLocEliberat, nr, nume, 1);
            printf("  %-14s | %-15s (%s) -> Loc eliberat #%d\n",
                   "[VIP-URGENTA]", nume, nr, primulLocEliberat->id);
            return;
        }
    } else {
        // Oaspete Normal -> Upgrade VIP dacă nu există VIP în parcare
        if (!existaVIPInParcare(head)) {
            for (p = head; p != NULL; p = p->next) {
                if (p->esteVIP && !p->ocupat) {
                    ocupaLoc(p, nr, nume, 0);
                    printf("  %-14s | %-15s (%s) -> Loc VIP #%d\n", "[UPGRADE VIP]", nume, nr, p->id);
                    return;
                }
            }
        }
        // Loc Standard liber
        for (p = head; p != NULL; p = p->next) {
            if (!p->esteVIP && !p->ocupat) {
                ocupaLoc(p, nr, nume, 0);
                printf("  %-14s | %-15s (%s) -> Loc STD #%d\n", "[STANDARD]", nume, nr, p->id);
                return;
            }
        }
    }

    // Subteran plin -> Stiva de afară
    pushUrgenta(urgenta, nr, nume);
    printf("  %-14s | %-15s (%s) -> Parcare AFARA\n", "[AFARA]", nume, nr);
}

void pleacaMasina(LocParcare *head, MasinaUrgenta **urgenta, char *nr) {
    LocParcare *loc = head;
    while (loc != NULL) {
        if (loc->ocupat && strcmp(loc->numarMasina, nr) == 0) break;
        loc = loc->next;
    }

    if (loc == NULL) {
        printf("  %-14s | Masina %s nu este in subteran.\n", "[EROARE]", nr);
        return;
    }

    printf("  %-14s | %-15s (%s) a eliberat Loc #%d [%s]\n",
           "[PLECARE]", loc->numeOaspete, loc->numarMasina, loc->id, loc->esteVIP ? "VIP" : "STD");
    elibereazaLoc(loc);

    // Promovăm un VIP de pe Standard dacă s-a eliberat un loc VIP
    if (loc->esteVIP) {
        for (LocParcare *p = head; p != NULL; p = p->next) {
            if (!p->esteVIP && p->ocupat && p->oaspeteVIP) {
                ocupaLoc(loc, p->numarMasina, p->numeOaspete, 1);
                printf("  %-14s |   -> %-15s promovat: STD #%d -> VIP #%d\n",
                       "[PROMOVARE]", p->numeOaspete, p->id, loc->id);
                elibereazaLoc(p);
                loc = p;
                break;
            }
        }
    }

    // Aducem prima mașină din stiva de afară pe locul rămas liber
    MasinaUrgenta *m = popUrgenta(urgenta);
    if (m != NULL) {
        ocupaLoc(loc, m->numarMasina, m->numeOaspete, 0);
        printf("  %-14s |   -> %-15s (%s) adus de AFARA pe Loc #%d\n",
               "[REVENIRE]", m->numeOaspete, m->numarMasina, loc->id);
        free(m);
    }
}

void afiseazaParcare(LocParcare *head) {
    afiseazaTitlu("STARE PARCARE SUBTERANA (LISTA SIMPLA)");
    printf("+-----+-----+--------+------------------+-----------------+--------+\n");
    printf("| Loc | Tip | Status | Oaspete          | Nr. Masina      | Grad   |\n");
    printf("+-----+-----+--------+------------------+-----------------+--------+\n");
    for (LocParcare *p = head; p != NULL; p = p->next) {
        printf("| #%-2d | %-3s | %-6s | %-16s | %-15s | %-6s |\n",
               p->id,
               p->esteVIP ? "VIP" : "STD",
               p->ocupat ? "OCUPAT" : "LIBER",
               p->numeOaspete,
               p->numarMasina,
               p->ocupat ? (p->oaspeteVIP ? "VIP" : "Normal") : "-");
    }
    printf("+-----+-----+--------+------------------+-----------------+--------+\n");
}

/* ==========================================
   5. BAGAJE (3 Cozi pe Priorități)
   ========================================== */

void initCoada(Coada *c) {
    c->prim = NULL;
    c->ultim = NULL;
}

void adaugaBagaj(Coada *c, int camera, char *descriere, int prioritate) {
    Bagaj *nou = (Bagaj*)malloc(sizeof(Bagaj));
    nou->camera = camera;
    strcpy(nou->descriere, descriere);
    nou->prioritate = prioritate;
    nou->next = NULL;

    if (c->ultim == NULL) {
        c->prim = c->ultim = nou;
    } else {
        c->ultim->next = nou;
        c->ultim = nou;
    }
}

Bagaj* scoateBagaj(Coada *c) {
    if (c->prim == NULL) return NULL;
    Bagaj *temp = c->prim;
    c->prim = c->prim->next;
    if (c->prim == NULL) c->ultim = NULL;
    return temp;
}

/* ==========================================
   6. MAJORDOMI (Listă Circulară)
   ========================================== */

Majordom* creeazaMajordomi(int nr) {
    if (nr <= 0) return NULL;
    Majordom *head = NULL, *ultim = NULL;

    for (int i = 1; i <= nr; i++) {
        Majordom *nou = (Majordom*)malloc(sizeof(Majordom));
        nou->id = i;
        nou->bagajeLivrate = 0;
        if (head == NULL) {
            head = ultim = nou;
        } else {
            ultim->next = nou;
            ultim = nou;
        }
    }
    ultim->next = head;
    return head;
}

// Procesează o coadă de bagaje și rotește majordomul curent
void proceseazaCoada(Majordom **curent, Coada *c, const char *eticheta) {
    Bagaj *b;
    while ((b = scoateBagaj(c)) != NULL) {
        printf("|   #%-5d | %-12s | %-6d | %-22s |\n",
               (*curent)->id, eticheta, b->camera, b->descriere);
        (*curent)->bagajeLivrate++;
        *curent = (*curent)->next;
        free(b);
    }
}

void livreazaBagaje(Majordom *curent, Coada *coadaVIP, Coada *coadaUrgent, Coada *coadaStandard) {
    if (curent == NULL) return;
    afiseazaTitlu("LIVRARE BAGAJE PE PRIORITATI (1-VIP, 2-URGENT, 3-STANDARD)");

    printf("+----------+--------------+--------+------------------------+\n");
    printf("| Majordom | Prioritate   | Camera | Descriere Bagaj        |\n");
    printf("+----------+--------------+--------+------------------------+\n");

    proceseazaCoada(&curent, coadaVIP,      "1 - VIP");
    proceseazaCoada(&curent, coadaUrgent,   "2 - URGENT");
    proceseazaCoada(&curent, coadaStandard, "3 - STANDARD");

    printf("+----------+--------------+--------+------------------------+\n");
}

void afiseazaMajordomi(Majordom *head) {
    if (head == NULL) return;
    afiseazaTitlu("RAPORT ACTIVITATE MAJORDOMI");
    printf("+--------------+----------------+\n");
    printf("| Majordom     | Bagaje Livrate |\n");
    printf("+--------------+----------------+\n");
    Majordom *p = head;
    do {
        printf("| Majordom #%-2d | %-14d |\n", p->id, p->bagajeLivrate);
        p = p->next;
    } while (p != head);
    printf("+--------------+----------------+\n");
}

/* ==========================================
   7. ELIBERARE MEMORIE & MAIN
   ========================================== */

void elibereazaParcare(LocParcare *head) {
    while (head != NULL) {
        LocParcare *temp = head;
        head = head->next;
        free(temp);
    }
}

void elibereazaUrgenta(MasinaUrgenta *varf) {
    while (varf != NULL) {
        MasinaUrgenta *temp = varf;
        varf = varf->next;
        free(temp);
    }
}

void elibereazaMajordomi(Majordom *head) {
    if (head == NULL) return;
    Majordom *p = head->next;
    while (p != head) {
        Majordom *temp = p;
        p = p->next;
        free(temp);
    }
    free(head);
}

int main() {
    FILE *f = fopen("date.txt", "r");
    if (f == NULL) {
        printf("Eroare: Nu s-a gasit fisierul 'date.txt'!\n");
        return 1;
    }

    LocParcare *parcare = NULL;
    MasinaUrgenta *parcareUrgenta = NULL;
    Majordom *majordomi = NULL;
    Coada coadaVIP, coadaUrgent, coadaStandard;
    initCoada(&coadaVIP);
    initCoada(&coadaUrgent);
    initCoada(&coadaStandard);

    afiseazaTitlu("JURNAL EVENIMENTE PARCARE");

    char comanda[20];
    while (fscanf(f, "%19s", comanda) == 1) {
        if (strcmp(comanda, "PARCARE") == 0) {
            int nrVIP, nrStd;
            fscanf(f, "%d %d", &nrVIP, &nrStd);
            parcare = creeazaParcare(nrVIP, nrStd);
        }
        else if (strcmp(comanda, "MAJORDOMI") == 0) {
            int nr;
            fscanf(f, "%d", &nr);
            majordomi = creeazaMajordomi(nr);
        }
        else if (strcmp(comanda, "MASINA") == 0) {
            char nr[20], nume[30];
            int esteVIP;
            fscanf(f, "%19s %29s %d", nr, nume, &esteVIP);
            parcheazaMasina(parcare, &parcareUrgenta, nr, nume, esteVIP);
        }
        else if (strcmp(comanda, "PLEACA") == 0) {
            char nr[20];
            fscanf(f, "%19s", nr);
            pleacaMasina(parcare, &parcareUrgenta, nr);
        }
        else if (strcmp(comanda, "BAGAJ") == 0) {
            int camera, prioritate;
            char desc[40];
            fscanf(f, "%d %39s %d", &camera, desc, &prioritate);
            if (prioritate == 1)      adaugaBagaj(&coadaVIP, camera, desc, 1);
            else if (prioritate == 2) adaugaBagaj(&coadaUrgent, camera, desc, 2);
            else                      adaugaBagaj(&coadaStandard, camera, desc, 3);
        }
    }
    fclose(f);

    afiseazaParcare(parcare);
    afiseazaUrgenta(parcareUrgenta);
    livreazaBagaje(majordomi, &coadaVIP, &coadaUrgent, &coadaStandard);
    afiseazaMajordomi(majordomi);

    elibereazaParcare(parcare);
    elibereazaUrgenta(parcareUrgenta);
    elibereazaMajordomi(majordomi);
    return 0;
}