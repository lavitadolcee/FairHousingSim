#include <stdio.h>
#include <windows.h> 
#include <stdlib.h>  
#include <string.h>
#include "animation.h"
#include "candidate.h" 
#include "apartment.h"
#include "lottery.h"
#include <io.h>  
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[95m"
#define CYAN "\033[36m"
#define WHITE "\033[37m"
#define RESET "\033[0m"
WORD GRASS_GREEN = FOREGROUND_GREEN | FOREGROUND_INTENSITY; 
WORD blue = FOREGROUND_BLUE | FOREGROUND_INTENSITY;
WORD pink = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
WORD yellow = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
WORD white = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
void setColor(WORD attributes)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, attributes);
}
void resetColor()
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}
void slowPrint(const char* text, int delayMs)
{
    for (size_t i = 0; i < strlen(text); i++)
    {
        printf("%c", text[i]);
        fflush(stdout);
        Sleep(delayMs);
    }
}
const char* getRandomColor()
{
    static const char* colors[] = { RED, GREEN, YELLOW, BLUE, MAGENTA, CYAN, WHITE };
    int numColors = sizeof(colors) / sizeof(colors[0]);
    int index = rand() % numColors;
    return colors[index];
}
void print_house(void) {

    slowPrint("                ____||____ \n",20);
    slowPrint("               ///////////\\ \n", 20);
    slowPrint("              ///////////  \\ \n", 20);
    slowPrint("              |    _    |  | \n", 20);
    slowPrint("              |[] | | []|[]| \n", 20);
    slowPrint("              |   | |   |  | \n", 20);
}
void printAsciiWelcome(void)
{
    system("cls");
    printf("\033[0;34m"); // Dark Blue
    printf("====================================================\n");
    printf("                                                    \n");
    printf("         F A I R     H O U S I N G                  \n");
    printf("                                                    \n");
    printf("====================================================\n");
    Sleep(400);
    printf("\n");
    printf("\033[1;36m"); // Sky Blue
    slowPrint("Dream homes, fair chances.\n", 50);
    resetColor();

    Sleep(300);

    slowPrint("Preparing the houses for you", 150);
    
    for (int i = 0; i < 3; i++)
    {
        printf("\033[1;33m");
        printf(".");
        fflush(stdout);
        Sleep(300);
    }
    printf("\n\n\n");
    printf("\033[1;31m");
    print_house();
    Sleep(400);
   
}
void printCandidateMenu()
{
    Sleep(300);
    printf("\033[0;37m");
    printf("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    printf("| ");
    printf("Participants Menu                               ");
    printf(" |\n");
    printf("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    printf("| 1. Add New Participant                          |\n");
    printf("| 2. Update Participant Details                   |\n");
    printf("| 3. Delete Participant                           |\n");
    printf("| 4. View All Participants                        |\n");
    printf("| 5. Search Participant by ID                     |\n");
    printf("| 6. Back to Main Menu                            |\n");
    printf("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    printf("\n");
    Sleep(300);
    printf("\033[1;33m");
    slowPrint(" Select the desired option to proceed...\n", 100);
}
void printMainMenu(void)
{
    printf("\033[0;37m");
    printf("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    printf("| ");
    printf("Choose from the following actions:             ");
    printf(" |\n");
    printf("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    printf("| 1.Start Lottery Simulation                      |\n");
    printf("| 2.View Reports                                  |\n");
    printf("| 3.Load Apartments File                          |\n");
    printf("| 4.Load Participants File                        |\n");
    printf("| 5.Exit                                          |\n");
    printf("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    Sleep(300);
    printf("\033[1;33m");
    slowPrint(" Select the desired option to proceed...\n", 100);
}
int create_demo_files(const char* cand_path, const char* apt_path) {
    FILE* cf = fopen(cand_path, "w");
    FILE* af = fopen(apt_path, "w");
    if (!cf || !af) {
        fprintf(stderr, "Failed to create demo files.\n");
        if (cf) fclose(cf);
        if (af) fclose(af);
        return -1;
    }
    // ----- Candidates -----
    fprintf(cf, "id,name,city,arrival_time,duration,rooms,price,allow_other_cities\n");
    // ✅ SUCCESSFUL ALLOCATIONS (arrive early, clear matches)
    fprintf(cf, "1,Alice,TelAviv,0.5,3.0,3,2000000,1\n");     // Will get apt 101
    fprintf(cf, "2,Bob,TelAviv,1.0,3.0,2,1700000,1\n");       // Will get apt 102
    // ❌ REJECTION REASONS - each candidate demonstrates one specific reason
    // REASON_NO_STOCK_IN_CITY
    fprintf(cf, "3,Charlie,Eilat,2.0,3.5,3,2000000,1\n");     // No apartments in Eilat at all
    // REASON_ROOMS_MISMATCH (in preferred city)
    fprintf(cf, "4,David,TelAviv,3.0,4.0,5,3000000,1\n");     // Wants 5 rooms, Tel Aviv has max 3
    // REASON_PRICE_OVER_BUDGET (in preferred city)
    fprintf(cf, "5,Eva,BeerSheva,4.0,4.5,4,1500000,1\n");     // Budget too low for BeerSheva apt
    // REASON_ALL_APTS_ALLOCATED (perfect match exists but taken)
    fprintf(cf, "6,Frank,TelAviv,15.0,3.0,3,2000000,1\n");    // Arrives after Alice takes his perfect match
    // REASON_CROSS_CITY_NOT_ALLOWED (good match exists in other city)
    fprintf(cf, "7,Gina,Haifa,5.0,4.0,4,2500000,0\n");       // Haifa full, Beer Sheva has match, but allow_other_cities=0
    // Additional cases for variety
    fprintf(cf, "8,Helen,TelAviv,16.0,3.0,2,1700000,1\n");    // Another ALL_APTS_ALLOCATED (arrives after Bob)
    fprintf(cf, "9,Ivan,Jerusalem,6.0,3.0,3,2000000,1\n");    // Another NO_STOCK_IN_CITY
    fprintf(cf, "10,Julia,BeerSheva,7.0,3.0,3,1000000,1\n");  // Another PRICE_OVER_BUDGET
    fclose(cf);
    // ----- Apartments -----
    fprintf(af, "id,city,rooms,price,allocated\n");
    // Tel Aviv - limited supply to create scarcity
    fprintf(af, "101,TelAviv,3,2000000,0\n");    // Will go to Alice
    fprintf(af, "102,TelAviv,2,1700000,0\n");    // Will go to Bob
    fprintf(af, "103,TelAviv,4,2800000,0\n");    // Too expensive for most, wrong size for others
    // Beer Sheva - expensive apartments
    fprintf(af, "201,BeerSheva,4,2400000,0\n");  // Good for Gina (if she allowed other cities)
    fprintf(af, "202,BeerSheva,3,1800000,0\n");  // Too expensive for Eva and Julia
    // Haifa - all pre-allocated to force rejections
    fprintf(af, "301,Haifa,4,2200000,1\n");      // Pre-allocated
    fprintf(af, "302,Haifa,3,1900000,1\n");      // Pre-allocated
    // Jerusalem - no apartments (like Eilat)
    fclose(af);
    return 0;
}
void handleMainMenu(void)
{
    const char* cand_file = "demo_candidates.csv";
    const char* apt_file = "demo_apartments.csv";
    const char* reports_folder = "reports";

    int choice = 0;
    int back_to_menu = 1;

    while (back_to_menu) {
        system("cls");            // Clear screen
        printAsciiWelcome();      // Banner
        printMainMenu();          // Menu

        printf("\nEnter choice (1-5): ");
        scanf_s("%d", &choice);

        switch (choice) {
        case 1: // Start simulation
            printf("\nCreating demo data...\n");
            if (create_demo_files(cand_file, apt_file) != 0) {
                printf("Failed to create demo data files.\n");
                system("pause");
                break;
            }
            printf("Running full simulation...\n");
            run_full_simulation(cand_file, apt_file, reports_folder);
            printf("\nSimulation completed! Reports generated in '%s'.\n", reports_folder);

            printf("\nPress any key to return to main menu...");
            system("pause");
            break;

        case 2: // View reports
            printf("\nReports are located in '%s' folder:\n", reports_folder);
            printf(" - alloc_summary.csv\n");
            printf(" - unmatched.txt\n");
            printf(" - city_stats.csv\n");
            printf("\nOpen them with Excel or Notepad to review.\n");

            printf("\nPress any key to return to main menu...");
            system("pause");
            break;

        case 3: // Load custom apartments file
        {
            char path[256];
            printf("Enter apartments file path: ");
            scanf_s("%s", path, (unsigned)_countof(path));
            printf("Feature not implemented yet. Will use %s for now.\n", path);

            printf("\nPress any key to return to main menu...");
            system("pause");
            break;
        }

        case 4: // Load custom participants file
        {
            char path[256];
            printf("Enter participants file path: ");
            scanf_s("%s", path, (unsigned)_countof(path));
            printf("Feature not implemented yet. Will use %s for now.\n", path);

            printf("\nPress any key to return to main menu...");
            system("pause");
            break;
        }

        case 5: // Exit
            printf("\nExiting program. Goodbye!\n");
            back_to_menu = 0;
            break;

        default:
            printf("\nInvalid choice! Please select 1-5.\n");
            system("pause");
            break;
        }
    }
}





