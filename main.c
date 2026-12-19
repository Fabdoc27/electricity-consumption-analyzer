#include <stdio.h>
#include <stdlib.h>

/* Slab limits in kWh: slab 1 is units 1 to 100, slab 2 is 101 to 200, slab 3 is 201 to 300 */
#define FIRST_SLAB_LIMIT 100
#define SECOND_SLAB_LIMIT 200
#define THIRD_SLAB_LIMIT 300

/* Price per kWh in Tk for each slab  */
#define RATE_FIRST_SLAB 5.00
#define RATE_SECOND_SLAB 7.00
#define RATE_THIRD_SLAB 9.00
#define RATE_ABOVE_THIRD_SLAB 11.00 /* for every kWh above the third slab */

/* Limits used by the reports */
#define LIMIT_KWH 250      /* a month above this many kWh is "over the limit" */
#define UNUSUAL_FACTOR 1.5 /* a month above 1.5 times the average is "unusual" */

/* Program limits */
#define MAX_RECORDS 100                     /* most months the program can store */
#define INPUT_LINE_SIZE 100                 /* most characters in one typed line */
#define FILE_NAME "electricity_records.txt" /* file where the records are saved */

/* Prototypes */
float calculateBill(float unitsUsed);
int readInt(char promptMessage[], int minimumValue, int maximumValue);
float readFloat(char promptMessage[], float minimumValue, float maximumValue);
float calculateTotal(float valuesToAdd[], int numberOfValues);
float calculateAverage(float valuesToAverage[], int numberOfValues);
int findIndexOfHighestValue(float valuesToSearch[], int numberOfValues);
int findIndexOfLowestValue(float valuesToSearch[], int numberOfValues);
int countMonthsOverLimit(float monthlyKilowattHours[], int numberOfValues);
int recordExists(int recordedMonths[], int recordedYears[], int numberOfRecords, int monthToFind, int yearToFind);
int fileExists(char fileNameToCheck[]);
int saveRecord(int monthToSave, int yearToSave, float kilowattHoursToSave, float billToSave);
int loadRecords(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[]);
void showMenu();
void displayRecords(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords);
void showHighestLowest(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], int numberOfRecords);
void showLimitComparison(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], int numberOfRecords);
void showUnusualMonths(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], int numberOfRecords);
void showAverage(float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords);
void showSummary(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords);
int addRecord(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords);

/**
 * @brief Starts the program. Loads the saved records from the file (if it exists),
 *        then shows the menu again and again and runs the chosen option until the
 *        user picks Exit.
 *
 * @return 0 when the program ends normally.
 */
int main() {
    int recordedMonths[MAX_RECORDS];
    int recordedYears[MAX_RECORDS];
    float monthlyKilowattHours[MAX_RECORDS];
    float monthlyBills[MAX_RECORDS];
    int numberOfRecords = 0;
    int userChoice;

    if (fileExists(FILE_NAME)) {
        numberOfRecords = loadRecords(recordedMonths, recordedYears, monthlyKilowattHours, monthlyBills);
        printf("Loaded %d saved record(s) from %s.\n", numberOfRecords, FILE_NAME);
    } else {
        printf("No saved file found. Starting with no records.\n");
    }

    do {
        showMenu();
        userChoice = readInt("Enter your choice (1 to 8): ", 1, 8);

        switch (userChoice) {
            case 1:
                numberOfRecords = addRecord(recordedMonths, recordedYears, monthlyKilowattHours, monthlyBills, numberOfRecords);
                break;
            case 2:
                displayRecords(recordedMonths, recordedYears, monthlyKilowattHours, monthlyBills, numberOfRecords);
                break;
            case 3:
                showHighestLowest(recordedMonths, recordedYears, monthlyKilowattHours, numberOfRecords);
                break;
            case 4:
                showAverage(monthlyKilowattHours, monthlyBills, numberOfRecords);
                break;
            case 5:
                showLimitComparison(recordedMonths, recordedYears, monthlyKilowattHours, numberOfRecords);
                break;
            case 6:
                showUnusualMonths(recordedMonths, recordedYears, monthlyKilowattHours, numberOfRecords);
                break;
            case 7:
                showSummary(recordedMonths, recordedYears, monthlyKilowattHours, monthlyBills, numberOfRecords);
                break;
            case 8:
                printf("\nGoodbye! Your records are saved in %s.\n", FILE_NAME);
                break;
        }
    } while (userChoice != 8);

    return 0;
}

/**
 * @brief Calculates the electricity bill for the given units using the slab tariff
 *        (5, 7, 9 and 11 Tk per unit as the usage goes up).
 *
 * @param[in] unitsUsed Electricity used in kWh.
 *
 * @return The bill in Tk.
 */
float calculateBill(float unitsUsed) {
    float remainingUnits = unitsUsed;
    float totalBill = 0;

    if (remainingUnits > THIRD_SLAB_LIMIT) {
        totalBill += (remainingUnits - THIRD_SLAB_LIMIT) * RATE_ABOVE_THIRD_SLAB;
        remainingUnits = THIRD_SLAB_LIMIT;
    }
    if (remainingUnits > SECOND_SLAB_LIMIT) {
        totalBill += (remainingUnits - SECOND_SLAB_LIMIT) * RATE_THIRD_SLAB;
        remainingUnits = SECOND_SLAB_LIMIT;
    }
    if (remainingUnits > FIRST_SLAB_LIMIT) {
        totalBill += (remainingUnits - FIRST_SLAB_LIMIT) * RATE_SECOND_SLAB;
        remainingUnits = FIRST_SLAB_LIMIT;
    }
    totalBill += remainingUnits * RATE_FIRST_SLAB;

    return totalBill;
}

/**
 * @brief Asks the user for a whole number and keeps asking until the number is
 *        inside the allowed range. Stops the program if the input ends.
 *
 * @param[in] promptMessage Text shown to the user, telling them what to type.
 * @param[in] minimumValue  Smallest number allowed.
 * @param[in] maximumValue  Largest number allowed.
 *
 * @return The valid whole number the user typed.
 */
int readInt(char promptMessage[], int minimumValue, int maximumValue) {
    char inputLine[INPUT_LINE_SIZE];
    long enteredNumber;
    char extraCharacter;
    int numbersFound;

    while (1) {
        printf("%s", promptMessage);

        if (fgets(inputLine, INPUT_LINE_SIZE, stdin) == NULL) {
            printf("\nInput ended. Closing the program.\n");
            exit(0);
        }

        numbersFound = sscanf(inputLine, "%ld %c", &enteredNumber, &extraCharacter);

        if (numbersFound == 1 && enteredNumber >= minimumValue && enteredNumber <= maximumValue) {
            return (int)enteredNumber;
        }
        printf("Invalid input. Please enter a whole number from %d to %d.\n", minimumValue, maximumValue);
    }
}

/**
 * @brief Asks the user for a number (decimals allowed) and keeps asking until the
 *        number is inside the allowed range. Stops the program if the input ends.
 *
 * @param[in] promptMessage Text shown to the user, telling them what to type.
 * @param[in] minimumValue  Smallest number allowed.
 * @param[in] maximumValue  Largest number allowed.
 *
 * @return The valid number the user typed.
 */
float readFloat(char promptMessage[], float minimumValue, float maximumValue) {
    char inputLine[INPUT_LINE_SIZE];
    float enteredNumber;
    char extraCharacter;
    int numbersFound;

    while (1) {
        printf("%s", promptMessage);

        if (fgets(inputLine, INPUT_LINE_SIZE, stdin) == NULL) {
            printf("\nInput ended. Closing the program.\n");
            exit(0);
        }

        numbersFound = sscanf(inputLine, "%f %c", &enteredNumber, &extraCharacter);

        if (numbersFound == 1 && enteredNumber >= minimumValue && enteredNumber <= maximumValue) {
            return enteredNumber;
        }
        printf("Invalid input. Please enter a number from %.2f to %.2f.\n", minimumValue, maximumValue);
    }
}

/**
 * @brief Adds up the first numberOfValues numbers in an array.
 *
 * @param[in] valuesToAdd    The numbers to add.
 * @param[in] numberOfValues How many numbers in the array are really used.
 *
 * @return The total (0 if there are no values).
 */
float calculateTotal(float valuesToAdd[], int numberOfValues) {
    float runningTotal = 0;
    int valueIndex;

    for (valueIndex = 0; valueIndex < numberOfValues; valueIndex++) {
        runningTotal = runningTotal + valuesToAdd[valueIndex];
    }

    return runningTotal;
}

/**
 * @brief Calculates the average of the first numberOfValues numbers in an array.
 *
 * @param[in] valuesToAverage The numbers to average.
 * @param[in] numberOfValues  How many numbers in the array are really used.
 *
 * @return The average (0 if there are no values).
 */
float calculateAverage(float valuesToAverage[], int numberOfValues) {
    if (numberOfValues <= 0) {
        return 0;
    }

    return calculateTotal(valuesToAverage, numberOfValues) / (float)numberOfValues;
}

/**
 * @brief Finds the position (index) of the highest value in an array.
 *        If two values tie, the first one wins.
 *
 * @param[in] valuesToSearch The numbers to search.
 * @param[in] numberOfValues How many numbers in the array are really used.
 *
 * @return The position of the highest value, or -1 if there are no values.
 */
int findIndexOfHighestValue(float valuesToSearch[], int numberOfValues) {
    int highestValueIndex = 0;
    int valueIndex;

    if (numberOfValues <= 0) {
        return -1;
    }

    for (valueIndex = 1; valueIndex < numberOfValues; valueIndex++) {
        if (valuesToSearch[valueIndex] > valuesToSearch[highestValueIndex]) {
            highestValueIndex = valueIndex;
        }
    }

    return highestValueIndex;
}

/**
 * @brief Finds the position (index) of the lowest value in an array.
 *        If two values tie, the first one wins.
 *
 * @param[in] valuesToSearch The numbers to search.
 * @param[in] numberOfValues How many numbers in the array are really used.
 *
 * @return The position of the lowest value, or -1 if there are no values.
 */
int findIndexOfLowestValue(float valuesToSearch[], int numberOfValues) {
    int lowestValueIndex = 0;
    int valueIndex;

    if (numberOfValues <= 0) {
        return -1;
    }

    for (valueIndex = 1; valueIndex < numberOfValues; valueIndex++) {
        if (valuesToSearch[valueIndex] < valuesToSearch[lowestValueIndex]) {
            lowestValueIndex = valueIndex;
        }
    }

    return lowestValueIndex;
}

/**
 * @brief Counts the months that used more than LIMIT_KWH kilowatt hours.
 *
 * @param[in] monthlyKilowattHours The kWh used in each month.
 * @param[in] numberOfValues       How many months are really stored.
 *
 * @return The number of months over the limit (0 if there are none).
 */
int countMonthsOverLimit(float monthlyKilowattHours[], int numberOfValues) {
    int monthsOverLimit = 0;
    int valueIndex;

    for (valueIndex = 0; valueIndex < numberOfValues; valueIndex++) {
        if (monthlyKilowattHours[valueIndex] > LIMIT_KWH) {
            monthsOverLimit++;
        }
    }

    return monthsOverLimit;
}

/**
 * @brief Checks whether a record for the given month and year is already saved.
 *
 * @param[in] recordedMonths  The saved month numbers.
 * @param[in] recordedYears   The saved years.
 * @param[in] numberOfRecords How many records are really stored.
 * @param[in] monthToFind     The month to look for (1 to 12).
 * @param[in] yearToFind      The year to look for.
 *
 * @return 1 if the month and year are already saved, 0 if not.
 */
int recordExists(int recordedMonths[], int recordedYears[], int numberOfRecords, int monthToFind, int yearToFind) {
    int recordIndex;

    for (recordIndex = 0; recordIndex < numberOfRecords; recordIndex++) {
        if (recordedMonths[recordIndex] == monthToFind && recordedYears[recordIndex] == yearToFind) {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Checks whether a file can be opened for reading.
 *
 * @param[in] fileNameToCheck The name of the file to check.
 *
 * @return 1 if the file can be opened, 0 if not (for example, it does not exist yet).
 */
int fileExists(char fileNameToCheck[]) {
    FILE *fileToCheck = fopen(fileNameToCheck, "r");

    if (fileToCheck == NULL) {
        return 0;
    }

    fclose(fileToCheck);
    return 1;
}

/**
 * @brief Adds one record at the end of the data file as a line:
 *        month year kilowattHours bill.
 *
 * @param[in] monthToSave         The month number (1 to 12).
 * @param[in] yearToSave          The year.
 * @param[in] kilowattHoursToSave The kWh used in that month.
 * @param[in] billToSave          The bill for that month, in Tk.
 *
 * @return 1 if the record was saved, 0 if the file could not be opened.
 */
int saveRecord(int monthToSave, int yearToSave, float kilowattHoursToSave, float billToSave) {
    FILE *recordFile = fopen(FILE_NAME, "a");

    if (recordFile == NULL) {
        return 0;
    }

    fprintf(recordFile, "%d %d %.2f %.2f\n", monthToSave, yearToSave, kilowattHoursToSave, billToSave);
    fclose(recordFile);

    return 1;
}

/**
 * @brief Reads every saved record from the data file into the four arrays.
 *
 * @param[out] recordedMonths       Array that receives the month numbers.
 * @param[out] recordedYears        Array that receives the years.
 * @param[out] monthlyKilowattHours Array that receives the kWh values.
 * @param[out] monthlyBills         Array that receives the bills.
 *
 * @return The number of records loaded (0 if the file does not exist or is empty).
 */
int loadRecords(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[]) {
    FILE *recordFile = fopen(FILE_NAME, "r");
    int numberOfRecordsLoaded = 0;

    if (recordFile == NULL) {
        return 0;
    }

    while (numberOfRecordsLoaded < MAX_RECORDS && fscanf(recordFile, "%d %d %f %f",
                                                         &recordedMonths[numberOfRecordsLoaded],
                                                         &recordedYears[numberOfRecordsLoaded],
                                                         &monthlyKilowattHours[numberOfRecordsLoaded],
                                                         &monthlyBills[numberOfRecordsLoaded]) == 4) {
        numberOfRecordsLoaded++;
    }

    fclose(recordFile);

    return numberOfRecordsLoaded;
}

/**
 * @brief Prints the main menu. It only prints; reading the choice is done elsewhere.
 */
void showMenu() {
    printf("\n===== Electricity Consumption Analyzer =====\n");
    printf("1. Add a monthly record\n");
    printf("2. View all records\n");
    printf("3. Show highest and lowest months\n");
    printf("4. Show average consumption\n");
    printf("5. Compare months with the limit\n");
    printf("6. Show unusually high months\n");
    printf("7. Show summary\n");
    printf("8. Exit\n");
}

/**
 * @brief Prints all saved records as a table. Prints a message if there are none.
 *
 * @param[in] recordedMonths       The saved month numbers.
 * @param[in] recordedYears        The saved years.
 * @param[in] monthlyKilowattHours The kWh used in each month.
 * @param[in] monthlyBills         The bill for each month.
 * @param[in] numberOfRecords      How many records are really stored.
 */
void displayRecords(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords) {
    int recordIndex;

    if (numberOfRecords <= 0) {
        printf("\nNo records saved yet.\n");
        return;
    }

    printf("\nMonth Year Consumption(kWh) Bill(Tk)\n");
    printf("--------------------------------------------\n");

    for (recordIndex = 0; recordIndex < numberOfRecords; recordIndex++) {
        printf("%d %d %.2f %.2f\n",
               recordedMonths[recordIndex],
               recordedYears[recordIndex],
               monthlyKilowattHours[recordIndex],
               monthlyBills[recordIndex]);
    }
}

/**
 * @brief Prints the months with the highest and the lowest consumption.
 *        Prints a message if there are no records.
 *
 * @param[in] recordedMonths       The saved month numbers.
 * @param[in] recordedYears        The saved years.
 * @param[in] monthlyKilowattHours The kWh used in each month.
 * @param[in] numberOfRecords      How many records are really stored.
 */
void showHighestLowest(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], int numberOfRecords) {
    int highestIndex = findIndexOfHighestValue(monthlyKilowattHours, numberOfRecords);
    int lowestIndex = findIndexOfLowestValue(monthlyKilowattHours, numberOfRecords);

    if (highestIndex == -1) {
        printf("\nNo records saved yet.\n");
        return;
    }

    printf("\nHighest consumption: month %d of %d with %.2f kWh\n",
           recordedMonths[highestIndex], recordedYears[highestIndex],
           monthlyKilowattHours[highestIndex]);
    printf("Lowest consumption: month %d of %d with %.2f kWh\n",
           recordedMonths[lowestIndex], recordedYears[lowestIndex],
           monthlyKilowattHours[lowestIndex]);
}

/**
 * @brief Prints each month's consumption and whether it is over or within
 *        LIMIT_KWH, then how many months went over. Prints a message if there
 *        are no records.
 *
 * @param[in] recordedMonths       The saved month numbers.
 * @param[in] recordedYears        The saved years.
 * @param[in] monthlyKilowattHours The kWh used in each month.
 * @param[in] numberOfRecords      How many records are really stored.
 */
void showLimitComparison(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], int numberOfRecords) {
    int recordIndex;

    if (numberOfRecords <= 0) {
        printf("\nNo records saved yet.\n");
        return;
    }

    printf("\nMonthly limit: %d kWh\n", LIMIT_KWH);

    for (recordIndex = 0; recordIndex < numberOfRecords; recordIndex++) {
        printf("Month %d of %d: %.2f kWh - %s\n",
               recordedMonths[recordIndex], recordedYears[recordIndex],
               monthlyKilowattHours[recordIndex],
               (monthlyKilowattHours[recordIndex] > LIMIT_KWH) ? "Over the limit" : "Within the limit");
    }

    printf("Months over the limit: %d of %d\n", countMonthsOverLimit(monthlyKilowattHours, numberOfRecords), numberOfRecords);
}

/**
 * @brief Prints the months that used more than UNUSUAL_FACTOR times the average.
 *        Prints a message if there are no records or no unusual months.
 *
 * @param[in] recordedMonths       The saved month numbers.
 * @param[in] recordedYears        The saved years.
 * @param[in] monthlyKilowattHours The kWh used in each month.
 * @param[in] numberOfRecords      How many records are really stored.
 */
void showUnusualMonths(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], int numberOfRecords) {
    float averageKilowattHours;
    float unusualThreshold;
    int unusualMonthsFound = 0;
    int recordIndex;

    if (numberOfRecords <= 0) {
        printf("\nNo records saved yet.\n");
        return;
    }

    averageKilowattHours = calculateAverage(monthlyKilowattHours, numberOfRecords);
    unusualThreshold = averageKilowattHours * UNUSUAL_FACTOR;

    printf("\nAverage: %.2f kWh. Unusual means more than %.2f kWh.\n",
           averageKilowattHours, unusualThreshold);

    for (recordIndex = 0; recordIndex < numberOfRecords; recordIndex++) {
        if (monthlyKilowattHours[recordIndex] > unusualThreshold) {
            printf("Month %d of %d: %.2f kWh\n",
                   recordedMonths[recordIndex], recordedYears[recordIndex],
                   monthlyKilowattHours[recordIndex]);
            unusualMonthsFound++;
        }
    }

    if (unusualMonthsFound == 0) {
        printf("No unusually high months found.\n");
    }
}

/**
 * @brief Prints the average consumption and the average bill.
 *        Prints a message if there are no records.
 *
 * @param[in] monthlyKilowattHours The kWh used in each month.
 * @param[in] monthlyBills         The bill for each month.
 * @param[in] numberOfRecords      How many records are really stored.
 */
void showAverage(float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords) {
    if (numberOfRecords <= 0) {
        printf("\nNo records saved yet.\n");
        return;
    }

    printf("\nAverage consumption: %.2f kWh\n", calculateAverage(monthlyKilowattHours, numberOfRecords));
    printf("Average bill: %.2f Tk\n", calculateAverage(monthlyBills, numberOfRecords));
}

/**
 * @brief Prints a summary: number of records, totals, averages, months over the
 *        limit, and the highest and lowest months. Prints a message if there are
 *        no records.
 *
 * @param[in] recordedMonths       The saved month numbers.
 * @param[in] recordedYears        The saved years.
 * @param[in] monthlyKilowattHours The kWh used in each month.
 * @param[in] monthlyBills         The bill for each month.
 * @param[in] numberOfRecords      How many records are really stored.
 */
void showSummary(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords) {
    if (numberOfRecords <= 0) {
        printf("\nNo records saved yet.\n");
        return;
    }

    printf("\n===== Summary =====\n");
    printf("Number of records: %d\n", numberOfRecords);
    printf("Total consumption: %.2f kWh\n", calculateTotal(monthlyKilowattHours, numberOfRecords));
    printf("Total bill: %.2f Tk\n", calculateTotal(monthlyBills, numberOfRecords));
    printf("Average consumption: %.2f kWh\n", calculateAverage(monthlyKilowattHours, numberOfRecords));
    printf("Average bill: %.2f Tk\n", calculateAverage(monthlyBills, numberOfRecords));
    printf("Months over the limit of %d kWh: %d\n",
           LIMIT_KWH, countMonthsOverLimit(monthlyKilowattHours, numberOfRecords));

    showHighestLowest(recordedMonths, recordedYears, monthlyKilowattHours, numberOfRecords);
}

/**
 * @brief Asks the user for a month, year and consumption, calculates the bill,
 *        saves the record to the file and adds it to the four arrays.
 *
 * @param[in,out] recordedMonths       The saved month numbers (a new one is added).
 * @param[in,out] recordedYears        The saved years (a new one is added).
 * @param[in,out] monthlyKilowattHours The kWh values (a new one is added).
 * @param[in,out] monthlyBills         The bills (a new one is added).
 * @param[in] numberOfRecords      How many records are stored before adding.
 *
 * @return The new number of records (the same number as before if nothing was added).
 */
int addRecord(int recordedMonths[], int recordedYears[], float monthlyKilowattHours[], float monthlyBills[], int numberOfRecords) {
    int monthToAdd;
    int yearToAdd;
    float kilowattHoursToAdd;
    float billToAdd;

    if (numberOfRecords >= MAX_RECORDS) {
        printf("\nStorage is full (%d records). No more records can be added.\n", MAX_RECORDS);
        return numberOfRecords;
    }

    monthToAdd = readInt("\nEnter the month as a number (1 to 12): ", 1, 12);
    yearToAdd = readInt("Enter the year (2000 to 2100): ", 2000, 2100);

    if (recordExists(recordedMonths, recordedYears, numberOfRecords, monthToAdd, yearToAdd)) {
        printf("A record for month %d of %d already exists. Nothing was added.\n", monthToAdd, yearToAdd);
        return numberOfRecords;
    }

    kilowattHoursToAdd = readFloat("Enter the electricity used in kWh (0 to 10000): ", 0, 10000);
    billToAdd = calculateBill(kilowattHoursToAdd);

    if (saveRecord(monthToAdd, yearToAdd, kilowattHoursToAdd, billToAdd) == 0) {
        printf("The record could not be saved to the file. Nothing was added.\n");
        return numberOfRecords;
    }

    recordedMonths[numberOfRecords] = monthToAdd;
    recordedYears[numberOfRecords] = yearToAdd;
    monthlyKilowattHours[numberOfRecords] = kilowattHoursToAdd;
    monthlyBills[numberOfRecords] = billToAdd;

    printf("Record saved. Bill for month %d of %d: %.2f Tk\n", monthToAdd, yearToAdd, billToAdd);

    return numberOfRecords + 1;
}
