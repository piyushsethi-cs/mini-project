#include <stdio.h>
#include <string.h>

#define MAX_CROPS 20
#define MAX_REGIONS 20

/* ---------- Color Codes ---------- */
#define RESET   "\033[0m"
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define CYAN    "\033[1;36m"

/* ---------- Structures ---------- */
typedef struct {
    char name[30];
    char soil[20];
    char water[10];
    float cost;
    float yield;
    float demand;
    float supply;
} Crop;

typedef struct {
    char name[30];
    float y1, y2, y3, y4;
} Price;

typedef struct {
    char region[30];
    char soil[20];
    char water[10];
} Region;

/* ---------- Global Data ---------- */
Crop crops[MAX_CROPS];
Price prices[MAX_CROPS];
Region regions[MAX_REGIONS];

int cropCount = 0;
int priceCount = 0;
int regionCount = 0;

/* ---------- Utility Functions ---------- */
float averagePrice(Price p) {
    return (p.y1 + p.y2 + p.y3 + p.y4) / 4.0;
}

float predictPrice(Crop c, Price p) {
    float avg = averagePrice(p);
    return avg * (c.demand / c.supply);
}

float calculateProfit(Crop c, float predictedPrice, float land) {
    float revenue = predictedPrice * c.yield * land * 0.7; // realism factor
    float cost = c.cost * land;
    return revenue - cost;
}

char* getRisk(Crop c) {
    float ratio = c.demand / c.supply;
    if (ratio > 1.2) return "Low";
    else if (ratio > 0.9) return "Medium";
    else return "High";
}

/* ---------- Money Formatter ---------- */
void formatMoney(float amount, char *output) {
    long num = (long)amount;
    int i = 0, j = 0, count = 0;
    char temp[20];

    sprintf(temp, "%ld", num);
    int len = strlen(temp);

    for (i = len - 1; i >= 0; i--) {
        output[j++] = temp[i];
        count++;
        if (count == 3 && i != 0) {
            output[j++] = ',';
            count = 0;
        }
    }
    output[j] = '\0';

    len = strlen(output);
    for (i = 0; i < len / 2; i++) {
        char t = output[i];
        output[i] = output[len - i - 1];
        output[len - i - 1] = t;
    }
}

/* ---------- File Loading ---------- */
void loadCrops() {
    FILE *fp = fopen("crops.csv", "r");
    char line[200];
    fgets(line, sizeof(line), fp);

    while (fgets(line, sizeof(line), fp)) {
        sscanf(line, "%[^,],%[^,],%[^,],%f,%f,%*f,%f,%f",
               crops[cropCount].name,
               crops[cropCount].soil,
               crops[cropCount].water,
               &crops[cropCount].cost,
               &crops[cropCount].yield,
               &crops[cropCount].demand,
               &crops[cropCount].supply);
        cropCount++;
    }
    fclose(fp);
}

void loadPrices() {
    FILE *fp = fopen("prices.csv", "r");
    char line[200];
    fgets(line, sizeof(line), fp);

    while (fgets(line, sizeof(line), fp)) {
        sscanf(line, "%[^,],%f,%f,%f,%f",
               prices[priceCount].name,
               &prices[priceCount].y1,
               &prices[priceCount].y2,
               &prices[priceCount].y3,
               &prices[priceCount].y4);
        priceCount++;
    }
    fclose(fp);
}

void loadRegions() {
    FILE *fp = fopen("region.csv", "r");
    char line[200];
    fgets(line, sizeof(line), fp);

    while (fgets(line, sizeof(line), fp)) {
        sscanf(line, "%[^,],%[^,],%*[^,],%s",
               regions[regionCount].region,
               regions[regionCount].soil,
               regions[regionCount].water);
        regionCount++;
    }
    fclose(fp);
}

/* ---------- Core Recommendation Module ---------- */
void recommendCrop() {
    int choice;
    float land, minBudget, maxBudget;

    printf("\nSelect Region:\n");
    for (int i = 0; i < regionCount; i++) {
        printf("%d. %s\n", i + 1, regions[i].region);
    }

    printf("Enter choice: ");
    scanf("%d", &choice);

    if (choice < 1 || choice > regionCount) {
        printf("Invalid region.\n");
        return;
    }

    Region selected = regions[choice - 1];

    printf("Enter land size (acres): ");
    scanf("%f", &land);

    printf("Enter minimum budget: ");
    scanf("%f", &minBudget);

    printf("Enter maximum budget: ");
    scanf("%f", &maxBudget);

    printf(CYAN "\nSoil: %s | Water: %s\n\n" RESET,
           selected.soil, selected.water);

    float bestProfit = -1;
    char bestCrop[30];

    for (int i = 0; i < cropCount; i++) {

        if (strcmp(crops[i].soil, selected.soil) != 0)
            continue;

        if (crops[i].cost < minBudget || crops[i].cost > maxBudget)
            continue;

        for (int j = 0; j < priceCount; j++) {
            if (strcmp(crops[i].name, prices[j].name) == 0) {

                float predicted = predictPrice(crops[i], prices[j]);
                float profit = calculateProfit(crops[i], predicted, land);
                char *risk = getRisk(crops[i]);

                char profitStr[30];
                formatMoney(profit, profitStr);

                printf(CYAN "-----------------------------\n" RESET);
                printf(GREEN "Crop: %s\n" RESET, crops[i].name);
                printf(YELLOW "Predicted Price: ₹%.2f\n" RESET, predicted);
                printf(BLUE "Profit: ₹%s\n" RESET, profitStr);

                if (strcmp(risk, "Low") == 0)
                    printf(GREEN "Risk: %s\n" RESET, risk);
                else if (strcmp(risk, "Medium") == 0)
                    printf(YELLOW "Risk: %s\n" RESET, risk);
                else
                    printf(RED "Risk: %s\n" RESET, risk);

                printf(CYAN "-----------------------------\n\n" RESET);

                if (profit > bestProfit) {
                    bestProfit = profit;
                    strcpy(bestCrop, crops[i].name);
                }
            }
        }
    }

    if (bestProfit > 0) {
        char bestProfitStr[30];
        formatMoney(bestProfit, bestProfitStr);

        printf(GREEN "\nBest Crop: %s\n" RESET, bestCrop);
        printf(GREEN "Expected Profit: ₹%s\n" RESET, bestProfitStr);
    } else {
        printf(RED "No suitable crop found.\n" RESET);
    }
}

/* ---------- Main Menu ---------- */
int main() {
    int option;

    loadCrops();
    loadPrices();
    loadRegions();

    while (1) {
        printf(CYAN "\n====== AGRIPLAN SYSTEM ======\n" RESET);
        printf(GREEN "1. New Crop Recommendation\n" RESET);
        printf(RED "2. Exit\n" RESET);
        printf("Enter choice: ");
        scanf("%d", &option);

        if (option == 1)
            recommendCrop();
        else if (option == 2)
            break;
        else
            printf("Invalid option.\n");
    }

    return 0;
}
