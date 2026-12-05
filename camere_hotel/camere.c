#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Camera {
    int numar;              // ex: 101, 501
    int etaj;               // calculat automat: numar / 100
    int esteVIP;            // 1 = Penthouse/VIP, 0 = Standard
    int ocupata;            // 1 = ocupata, 0 = libera
    char numeOaspete[30];
    struct Camera *stanga;
    struct Camera *dreapta;
} Camera;

void afiseazaTitluCamere(const char *titlu) {
    printf("\n====================================================================\n");
    printf("  %s\n", titlu);
    printf("====================================================================\n");
}

Camera* creeazaCamera(int numar, int esteVIP) {
    Camera *nou = (Camera*)malloc(sizeof(Camera));
    nou->numar = numar;
    nou->etaj = numar / 100;
    nou->esteVIP = esteVIP;
    nou->ocupata = 0;
    strcpy(nou->numeOaspete, "-");
    nou->stanga = NULL;
    nou->dreapta = NULL;
    return nou;
}

// Inserare recursiva in arbore dupa numarul camerei
Camera* insereazaCamera(Camera *rad, int numar, int esteVIP) {
    if (rad == NULL) return creeazaCamera(numar, esteVIP);

    if (numar < rad->numar)
        rad->stanga = insereazaCamera(rad->stanga, numar, esteVIP);
    else if (numar > rad->numar)
        rad->dreapta = insereazaCamera(rad->dreapta, numar, esteVIP);

    return rad;
}

// Cautare rapida O(log n) dupa numarul camerei
Camera* cautaCamera(Camera *rad, int numar) {
    if (rad == NULL || rad->numar == numar) return rad;
    if (numar < rad->numar) return cautaCamera(rad->stanga, numar);
    return cautaCamera(rad->dreapta, numar);
}

// Cauta o camera VIP libera de sus in jos (parcurgere DRS: etajele mari primele)
Camera* gasesteCameraVIP(Camera *rad) {
    if (rad == NULL) return NULL;
    Camera *gasit = gasesteCameraVIP(rad->dreapta);
    if (gasit != NULL) return gasit;
    if (rad->esteVIP && !rad->ocupata) return rad;
    return gasesteCameraVIP(rad->stanga);
}

// Cauta o camera Standard libera de jos in sus (parcurgere SRD: etajele mici primele)
Camera* gasesteCameraStandard(Camera *rad) {
    if (rad == NULL) return NULL;
    Camera *gasit = gasesteCameraStandard(rad->stanga);
    if (gasit != NULL) return gasit;
    if (!rad->esteVIP && !rad->ocupata) return rad;
    return gasesteCameraStandard(rad->dreapta);
}

void cazeazaOaspete(Camera *rad, char *nume, int esteVIP) {
    Camera *cam = esteVIP ? gasesteCameraVIP(rad) : gasesteCameraStandard(rad);

    if (cam != NULL) {
        cam->ocupata = 1;
        strcpy(cam->numeOaspete, nume);
        printf("  %-14s | %-15s -> Camera #%d (Etaj %d, %s)\n",
               esteVIP ? "[CAZARE VIP]" : "[CAZARE STD]",
               nume, cam->numar, cam->etaj, cam->esteVIP ? "VIP" : "STD");
    } else {
        printf("  %-14s | Nu mai exista camere libere pentru %s!\n", "[PLIN]", nume);
    }
}

void checkoutOaspete(Camera *rad, int numar) {
    Camera *cam = cautaCamera(rad, numar);
    if (cam == NULL || !cam->ocupata) {
        printf("  %-14s | Camera #%d nu exista sau este deja libera.\n", "[EROARE]", numar);
        return;
    }
    printf("  %-14s | %-15s a eliberat Camera #%d (Etaj %d)\n",
           "[CHECKOUT]", cam->numeOaspete, cam->numar, cam->etaj);
    cam->ocupata = 0;
    strcpy(cam->numeOaspete, "-");
}

/* ==========================================
   5. AFISARE IN-ORDINE (SORTAT PE ETAJE)
   ========================================== */

void afiseazaCamereRec(Camera *rad) {
    if (rad == NULL) return;
    afiseazaCamereRec(rad->stanga);
    printf("| #%-5d | %-4d | %-3s | %-6s | %-20s |\n",
           rad->numar,
           rad->etaj,
           rad->esteVIP ? "VIP" : "STD",
           rad->ocupata ? "OCUPAT" : "LIBER",
           rad->numeOaspete);
    afiseazaCamereRec(rad->dreapta);
}

void afiseazaHotel(Camera *rad) {
    afiseazaTitluCamere("STARE CAMERE HOTEL (ARBORE BINAR - SORTAT PE ETAJE)");
    printf("+--------+------+-----+--------+----------------------+\n");
    printf("| Camera | Etaj | Tip | Status | Oaspete              |\n");
    printf("+--------+------+-----+--------+----------------------+\n");
    afiseazaCamereRec(rad);
    printf("+--------+------+-----+--------+----------------------+\n");
}

void elibereazaArbore(Camera *rad) {
    if (rad == NULL) return;
    elibereazaArbore(rad->stanga);
    elibereazaArbore(rad->dreapta);
    free(rad);
}

/* ==========================================
   6. MAIN (Rulare independenta)
   ========================================== */

int main() {
    FILE *f = fopen("camere.txt", "r");
    if (f == NULL) {
        printf("Eroare: Nu s-a gasit fisierul 'camere.txt'!\n");
        return 1;
    }

    Camera *hotel = NULL;
    afiseazaTitluCamere("JURNAL RECEPTIE & CAZARE");

    char comanda[20];
    while (fscanf(f, "%19s", comanda) == 1) {
        if (strcmp(comanda, "CAMERA") == 0) {
            int nr, esteVIP;
            fscanf(f, "%d %d", &nr, &esteVIP);
            hotel = insereazaCamera(hotel, nr, esteVIP);
        }
        else if (strcmp(comanda, "CAZARE") == 0) {
            char nume[30];
            int esteVIP;
            fscanf(f, "%29s %d", nume, &esteVIP);
            cazeazaOaspete(hotel, nume, esteVIP);
        }
        else if (strcmp(comanda, "CHECKOUT") == 0) {
            int nr;
            fscanf(f, "%d", &nr);
            checkoutOaspete(hotel, nr);
        }
    }
    fclose(f);

    afiseazaHotel(hotel);
    elibereazaArbore(hotel);
    return 0;
}