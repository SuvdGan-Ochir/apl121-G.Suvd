/*
 * APL121 - Bie daalt No2 - Mini project
 * Sedev 1: Tegsh, sondgoin udur
 * System: UB Car Restriction Management System
 *
 * Rule:
 * Monday-Friday: last digit 1/6, 2/7, 3/8, 4/9, 5/0 is restricted
 * on the matching weekday. Saturday and Sunday: no restriction.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define MAX_CARS 200
#define PLATE_LEN 20
#define OWNER_LEN 50
#define MODEL_LEN 30
#define DATA_FILE "data/cars.txt"

typedef struct {
    char plate[PLATE_LEN];
    char owner[OWNER_LEN];
    char model[MODEL_LEN];
    int lastDigit;
    int violationCount;
} Car;

/* Function prototypes */
const char *dayName(int day);
int canDrive(int digit, int day);
void readLine(const char *prompt, char *buffer, size_t size);
int readInt(const char *prompt, int min, int max);
int loadCars(Car cars[], int *count);
int saveCars(const Car cars[], int count);
void addCar(Car cars[], int *count);
void listCars(const Car cars[], int count);
int findCarIndex(const Car cars[], int count, const char *plate);
void searchCar(const Car cars[], int count);
void deleteCar(Car cars[], int *count);
void updateCar(Car cars[], int count);
void filterByDay(const Car cars[], int count);
void sortByViolations(Car cars[], int count);
int recursiveViolationCount(const Car cars[], int count);
void showStatistics(const Car cars[], int count);
void showMenu(void);

const char *dayName(int day) {
    switch (day) {
        case 1: return "Davaa";
        case 2: return "Myagmar";
        case 3: return "Lhagva";
        case 4: return "Purev";
        case 5: return "Baasan";
        case 6: return "Byamba";
        case 7: return "Nyam";
        default: return "Unknown";
    }
}

/* Returns 1 when the car may drive, otherwise 0. */
int canDrive(int digit, int day) {
    if (day >= 6) return 1;
    return (digit % 5) != (day % 5);
}

/* Safe line input: avoids scanf buffer problems and handles long input. */
void readLine(const char *prompt, char *buffer, size_t size) {
    size_t length;
    int ch;

    for (;;) {
        printf("%s", prompt);
        if (fgets(buffer, (int)size, stdin) == NULL) {
            printf("\nInput ended. Exiting.\n");
            exit(EXIT_SUCCESS);
        }

        length = strlen(buffer);
        if (length > 0 && buffer[length - 1] == '\n') {
            buffer[length - 1] = '\0';
            break;
        }

        if (feof(stdin)) break;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
        printf("Input is too long. Please try again.\n");
    }

    /* File format uses | as a field separator. */
    if (strchr(buffer, '|') != NULL) {
        printf("The character '|' is not allowed. Please enter again.\n");
        readLine(prompt, buffer, size);
    }
}

int readInt(const char *prompt, int min, int max) {
    char buffer[100];
    char *end;
    long value;

    for (;;) {
        readLine(prompt, buffer, sizeof(buffer));
        errno = 0;
        value = strtol(buffer, &end, 10);
        while (isspace((unsigned char)*end)) end++;

        if (buffer[0] != '\0' && *end == '\0' &&
            errno != ERANGE && value >= min && value <= max) {
            return (int)value;
        }
        printf("Invalid input. Enter a number from %d to %d.\n", min, max);
    }
}

int findCarIndex(const Car cars[], int count, const char *plate) {
    int i;
    for (i = 0; i < count; i++) {
        if (strcmp(cars[i].plate, plate) == 0) return i;
    }
    return -1;
}

int loadCars(Car cars[], int *count) {
    FILE *file = fopen(DATA_FILE, "r");
    int loaded = 0, matched, ch;
    Car car;

    *count = 0;
    if (file == NULL) return 0;

    while (*count < MAX_CARS) {
        matched = fscanf(file, " %19[^|]|%49[^|]|%29[^|]|%d|%d",
                         car.plate, car.owner, car.model,
                         &car.lastDigit, &car.violationCount);
        if (matched == EOF) break;

        /* Skip the rest of this record, including its newline. */
        while ((ch = fgetc(file)) != '\n' && ch != EOF) { }

        if (matched == 5 &&
            car.lastDigit >= 0 && car.lastDigit <= 9 &&
            car.violationCount >= 0 &&
            findCarIndex(cars, *count, car.plate) == -1) {
            cars[*count] = car;
            (*count)++;
            loaded++;
        }
    }

    fclose(file);
    return loaded;
}

int saveCars(const Car cars[], int count) {
    FILE *file = fopen(DATA_FILE, "w");
    int i;

    if (file == NULL) {
        printf("Error: cannot open %s for writing.\n", DATA_FILE);
        return 0;
    }

    for (i = 0; i < count; i++) {
        fprintf(file, "%s|%s|%s|%d|%d\n",
                cars[i].plate, cars[i].owner, cars[i].model,
                cars[i].lastDigit, cars[i].violationCount);
    }

    fclose(file);
    return 1;
}

void addCar(Car cars[], int *count) {
    Car car;

    if (*count >= MAX_CARS) {
        printf("Car list is full.\n");
        return;
    }

    readLine("Plate number: ", car.plate, sizeof(car.plate));
    if (strlen(car.plate) == 0) {
        printf("Plate number cannot be empty.\n");
        return;
    }
    if (findCarIndex(cars, *count, car.plate) != -1) {
        printf("This plate number already exists.\n");
        return;
    }

    readLine("Owner name: ", car.owner, sizeof(car.owner));
    if (strlen(car.owner) == 0) {
        printf("Owner name cannot be empty.\n");
        return;
    }
    readLine("Car brand/model: ", car.model, sizeof(car.model));
    if (strlen(car.model) == 0) {
        printf("Car model cannot be empty.\n");
        return;
    }

    car.lastDigit = readInt("Last digit (0-9): ", 0, 9);
    car.violationCount = readInt("Violation count (0-100000): ", 0, 100000);
    cars[*count] = car;
    (*count)++;
    printf("Car added successfully.\n");
}

void listCars(const Car cars[], int count) {
    int i;
    if (count == 0) {
        printf("No registered cars.\n");
        return;
    }

    printf("\n%-4s %-18s %-22s %-18s %-10s %-10s\n",
           "No.", "Plate", "Owner", "Model", "Last digit", "Violations");
    printf("-------------------------------------------------------------------------------\n");
    for (i = 0; i < count; i++) {
        printf("%-4d %-18s %-22s %-18s %-10d %-10d\n",
               i + 1, cars[i].plate, cars[i].owner, cars[i].model,
               cars[i].lastDigit, cars[i].violationCount);
    }
}

void searchCar(const Car cars[], int count) {
    char plate[PLATE_LEN];
    int index;

    readLine("Enter plate number to search: ", plate, sizeof(plate));
    index = findCarIndex(cars, count, plate);
    if (index == -1) {
        printf("Car not found.\n");
        return;
    }

    printf("Found: %s | Owner: %s | Model: %s | Last digit: %d | Violations: %d\n",
           cars[index].plate, cars[index].owner, cars[index].model,
           cars[index].lastDigit, cars[index].violationCount);
}

void deleteCar(Car cars[], int *count) {
    char plate[PLATE_LEN];
    int index, i;

    readLine("Enter plate number to delete: ", plate, sizeof(plate));
    index = findCarIndex(cars, *count, plate);
    if (index == -1) {
        printf("Car not found.\n");
        return;
    }

    for (i = index; i < *count - 1; i++) {
        cars[i] = cars[i + 1];
    }
    (*count)--;
    printf("Car deleted successfully.\n");
}

void updateCar(Car cars[], int count) {
    char plate[PLATE_LEN];
    int index;

    readLine("Enter plate number to update: ", plate, sizeof(plate));
    index = findCarIndex(cars, count, plate);
    if (index == -1) {
        printf("Car not found.\n");
        return;
    }

    printf("Updating %s. Enter the new details.\n", cars[index].plate);
    readLine("New owner name: ", cars[index].owner, sizeof(cars[index].owner));
    readLine("New car brand/model: ", cars[index].model, sizeof(cars[index].model));
    cars[index].lastDigit = readInt("New last digit (0-9): ", 0, 9);
    cars[index].violationCount = readInt("New violation count: ", 0, 100000);
    printf("Car updated successfully.\n");
}

void filterByDay(const Car cars[], int count) {
    int day = readInt("Day (1=Mon ... 7=Sun): ", 1, 7);
    int i, found = 0;

    printf("\nCars allowed to drive on %s:\n", dayName(day));
    for (i = 0; i < count; i++) {
        if (canDrive(cars[i].lastDigit, day)) {
            printf("%s | %s | %s\n",
                   cars[i].plate, cars[i].owner, cars[i].model);
            found++;
        }
    }
    if (found == 0) printf("No cars match this filter.\n");
    printf("Total allowed: %d\n", found);
}

/* Bubble sort: highest violation count first. */
void sortByViolations(Car cars[], int count) {
    int i, j;
    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - i - 1; j++) {
            if (cars[j].violationCount < cars[j + 1].violationCount) {
                Car temp = cars[j];
                cars[j] = cars[j + 1];
                cars[j + 1] = temp;
            }
        }
    }
    printf("Cars sorted by violation count (highest first).\n");
}

/* Recursive function: sums violation counts from the array. */
int recursiveViolationCount(const Car cars[], int count) {
    if (count <= 0) return 0;
    return cars[count - 1].violationCount +
           recursiveViolationCount(cars, count - 1);
}

void showStatistics(const Car cars[], int count) {
    int total, i, max = 0;

    if (count == 0) {
        printf("No data for statistics.\n");
        return;
    }

    total = recursiveViolationCount(cars, count);
    for (i = 0; i < count; i++) {
        if (cars[i].violationCount > max) max = cars[i].violationCount;
    }

    printf("\n--- Statistics ---\n");
    printf("Registered cars: %d\n", count);
    printf("Total violations (recursive calculation): %d\n", total);
    printf("Average violations per car: %.2f\n", (double)total / count);
    printf("Highest violation count: %d\n", max);
}

void showMenu(void) {
    printf("\n========== UB CAR RESTRICTION SYSTEM ==========\n");
    printf("1. Add a car\n");
    printf("2. List all cars\n");
    printf("3. Search car by plate\n");
    printf("4. Delete a car\n");
    printf("5. Update car information\n");
    printf("6. Filter cars by driving day\n");
    printf("7. Sort by violation count\n");
    printf("8. Show statistics\n");
    printf("0. Save and exit\n");
    printf("===============================================\n");
}

int main(void) {
    Car cars[MAX_CARS];
    int count = 0, loaded, choice;
    loaded = loadCars(cars, &count);
    printf("Loaded %d car record(s).\n", loaded);
    do {
        showMenu();
        choice = readInt("Choose: ", 0, 8);
        switch (choice) {
            case 1: addCar(cars, &count); saveCars(cars, count); break;
            case 2: listCars(cars, count); break;
            case 3: searchCar(cars, count); break;
            case 4: deleteCar(cars, &count); saveCars(cars, count); break;
            case 5: updateCar(cars, count); saveCars(cars, count); break;
            case 6: filterByDay(cars, count); break;
            case 7: sortByViolations(cars, count); saveCars(cars, count); break;
            case 8: showStatistics(cars, count); break;
            case 0: saveCars(cars, count); printf("Data saved. Goodbye!\n"); break;
        }
    } while (choice != 0);
    return 0;
}
