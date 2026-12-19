# Electricity Consumption Analyzer

A menu-driven C program that records monthly electricity use, calculates slab-tariff bills, saves everything to a file, and reports trends from the saved data.

![Main menu of the Electricity Consumption Analyzer](docs/menu.png)

## Features

- Add a monthly record (kWh) and get the bill calculated automatically
- Slab tariff billing: 5, 7, 9 and 11 Tk per kWh as usage rises
- Records saved to a text file and loaded again on the next start
- Highest and lowest consumption months
- Average consumption and average bill
- Comparison of every month against a 250 kWh limit
- Detection of unusually high months (more than 1.5 times the average)
- Summary of totals, averages and extremes
- Input validation: wrong input is refused, duplicate months are rejected, and a missing data file is handled

## Quick start

You need a C compiler such as GCC.

```bash
git clone https://github.com/Fabdoc27/electricity-consumption-analyzer.git
cd electricity-consumption-analyzer
```

Copy the sample data into place (optional, but it lets you try every report straight away):

```bash
# Windows (PowerShell)
copy data\sample_records.txt electricity_records.txt

# Linux / macOS
cp data/sample_records.txt electricity_records.txt
```

Compile and run:

```bash
gcc main.c -o main
./main          # on Windows: .\main
```

Without a data file, the program starts empty and creates `electricity_records.txt` when you add your first record.

## Example

Adding month 3 of 2026 with 240.5 kWh gives a bill of **1564.50 Tk**:

| Slab | Units         | Rate      | Cost           |
| ---- | ------------- | --------- | -------------- |
| 1    | first 100 kWh | 5 Tk      | 500.00         |
| 2    | next 100 kWh  | 7 Tk      | 700.00         |
| 3    | next 40.5 kWh | 9 Tk      | 364.50         |
|      |               | **Total** | **1564.50 Tk** |

## How it works

`main()` shows the menu in a loop and calls one function for each choice. Each function does one job.

| Menu option           | Function              | Helpers it calls                                                                  |
| --------------------- | --------------------- | --------------------------------------------------------------------------------- |
| 1. Add a record       | `addRecord`           | `readInt`, `recordExists`, `readFloat`, `calculateBill`, `saveRecord`             |
| 2. View all records   | `displayRecords`      |                                                                                   |
| 3. Highest and lowest | `showHighestLowest`   | `findIndexOfHighestValue`, `findIndexOfLowestValue`                               |
| 4. Average            | `showAverage`         | `calculateAverage`, `calculateTotal`                                              |
| 5. Compare with limit | `showLimitComparison` | `countMonthsOverLimit`                                                            |
| 6. Unusual months     | `showUnusualMonths`   | `calculateAverage`, `calculateTotal`                                              |
| 7. Summary            | `showSummary`         | `calculateTotal`, `calculateAverage`, `countMonthsOverLimit`, `showHighestLowest` |
| 8. Exit               |                       |                                                                                   |

**Data in memory:** four parallel arrays (month, year, kWh, bill). The same index in each array is one record.

**Data on disk:** one line per record, in the format `month year kWh bill`:

```
3 2026 240.50 1564.50
```

## Design decisions

- **Single-responsibility functions.** Twenty small functions plus `main()`, each with a docblock that states its purpose, parameters and return value. I brought this habit over from web development (Laravel).
- **Parallel arrays instead of structs.** Structs hadn't been covered yet in the course, so I kept the data model simple and the code easy for the whole team to explain.
- **Safe input handling.** Input is read as a whole line with `fgets` and checked with `sscanf`, so inputs like `3abc` or a month of `13` can't crash the program or corrupt a record.
- **Edge cases.** The program handles a missing data file, a duplicate month, and a full record store.
- **Descriptive names.** Variables and functions are named for what they do, so the code reads like the problem it solves.

## Limitations and next steps

- Tariff rates and limits are sample values, not real utility rates
- Stores at most 100 records
- Records can only be added, not edited or deleted
- Records aren't sorted by date

A v2 could use `struct`s, dynamic memory, edit and delete, sorting, and separate tariffs for homes, shops and factories.

## About

First-semester project for the Structured Programming Language Lab at UITS (Autumn 2026), built as a team of three. I designed the program and wrote all the code and the flowchart. Ratul tested it, and Ratul and Mahfuz prepared the presentation slides.
