/* ==========================================================================
   CRAS - Course Routine Advising System
   CSE103: Structured Programming - Final Project - East West University
   ========================================================================== */

#include <stdio.h>
#include <string.h>

#define DAYS                  5    
#define PERIODS               6    
#define MAX_SECTIONS        100
#define MAX_PLAN              8    
#define MAX_MEETINGS          3    
#define MAX_CREDIT         15.0f   
#define MAX_PER_DAY           3    
#define FREE                 -1    

#define CODE_LEN     10
#define TITLE_LEN    40
#define FACULTY_LEN  30
#define ROOM_LEN     12
#define LINE_LEN    256

#define CATALOGUE_SIZE       10    
#define FINISH                0   


struct Meeting { int day; int period; };

struct Section {
    int   id;
    char  courseCode[CODE_LEN];
    char  courseTitle[TITLE_LEN];
    int   sectionNo;
    float credit;
    char  faculty[FACULTY_LEN];
    char  room[ROOM_LEN];
    int   capacity;
    int   enrolled;
    int   meetingCount;                 
    struct Meeting meets[MAX_MEETINGS]; 
};


const char *DAY_NAME[DAYS] = { "SUN", "MON", "TUE", "WED", "THU" };


const char *PERIOD_TIME[PERIODS] = {
    "08:30-10:00", "10:10-11:40", "11:50-13:20",
    "13:30-15:00", "15:10-16:40", "16:50-18:20"
};

#define T_RULE "+----+--------+-----+-----+----------+---------+" \
               "--------------------------+-------+\n"
#define T_HEAD "| ID | Course | Sec | Cr  | Faculty  | Room    |" \
               " Class periods            | Seats |\n"


void readLine(const char *prompt, char *buf, int size)
{
    int c, i, len;

    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nInput stream closed. Ending course selection.\n");
        buf[0] = '0';                      
        buf[1] = '\0';
        return;
    }
    if (strchr(buf, '\n') == NULL) {
        while ((c = getchar()) != '\n' && c != EOF) { /* drain the tail */ }
    } else {
        buf[strcspn(buf, "\n")] = '\0';
    }
    for (i = 0; buf[i] == ' ' || buf[i] == '\t'; i++) { }   
    if (i > 0) memmove(buf, buf + i, strlen(buf + i) + 1);
    len = (int)strlen(buf);                                  
    while (len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\t')) buf[--len] = '\0';
}

int readInt(const char *prompt, int min, int max)
{
    char buf[LINE_LEN], junk;
    int  value;

    for (;;) {
        readLine(prompt, buf, LINE_LEN);
        if (sscanf(buf, "%d %c", &value, &junk) != 1)
            printf("  >> Invalid input. Whole numbers only, please.\n");
        else if (value < min || value > max)
            printf("  >> Please enter a number between %d and %d.\n", min, max);
        else
            return value;
    }
}


int findSectionById(struct Section cat[], int count, int id)
{
    int i;
    for (i = 0; i < count; i++) if (cat[i].id == id) return i;
    return -1;
}


int planPosition(int plan[], int planCount, int id)
{
    int i;
    for (i = 0; i < planCount; i++) if (plan[i] == id) return i;
    return -1;
}


int sameCourseInPlan(struct Section cat[], int catCount,
                     int plan[], int planCount, int index)
{
    int i, k;

    for (i = 0; i < planCount; i++) {
        k = findSectionById(cat, catCount, plan[i]);
        if (k >= 0 && strcmp(cat[k].courseCode, cat[index].courseCode) == 0)
            return k;
    }
    return -1;
}


int registeredIndexes(struct Section cat[], int catCount,
                      int plan[], int planCount, int idx[])
{
    int i, index, n = 0;

    for (i = 0; i < planCount; i++)
        if ((index = findSectionById(cat, catCount, plan[i])) >= 0) idx[n++] = index;
    return n;
}


void showSections(struct Section cat[], int idx[], int n)
{
    char times[64], piece[24], seats[12];
    int  i, m;

    printf(T_RULE T_HEAD T_RULE);
    for (i = 0; i < n; i++) {
        struct Section *s = &cat[idx[i]];
        times[0] = '\0';
        for (m = 0; m < s->meetingCount; m++) {
            snprintf(piece, sizeof piece, "%s%s P%d", (m ? " / " : ""),
                     DAY_NAME[s->meets[m].day], s->meets[m].period + 1);
            if (strlen(times) + strlen(piece) < sizeof times) strcat(times, piece);
        }
        snprintf(seats, sizeof seats, "%d/%d", s->enrolled, s->capacity);
        printf("| %-2d | %-6s | %-3d | %-3.1f | %-8.8s | %-7.7s | %-24.24s | %-5s |\n",
               s->id, s->courseCode, s->sectionNo, s->credit, s->faculty,
               s->room, times, seats);
    }
    printf(T_RULE);
}




void buildGrid(struct Section cat[], int catCount, int plan[], int planCount,
               int grid[DAYS][PERIODS], int daily[DAYS])
{
    int d, p, i, m, idx;

    for (d = 0; d < DAYS; d++) {
        daily[d] = 0;
        for (p = 0; p < PERIODS; p++) grid[d][p] = FREE;
    }
    for (i = 0; i < planCount; i++) {
        idx = findSectionById(cat, catCount, plan[i]);
        if (idx < 0) continue;                    
        for (m = 0; m < cat[idx].meetingCount; m++) {
            grid[cat[idx].meets[m].day][cat[idx].meets[m].period] = idx;
            daily[cat[idx].meets[m].day]++;
        }
    }
}


int findClash(struct Section *s, int grid[DAYS][PERIODS],
              int *cDay, int *cPeriod, int *cOwner)
{
    int m, d, p;

    for (m = 0; m < s->meetingCount; m++) {
        d = s->meets[m].day;
        p = s->meets[m].period;
        if (grid[d][p] != FREE) {
            *cDay = d; *cPeriod = p; *cOwner = grid[d][p];
            return 1;
        }
    }
    return 0;
}

int dailyLimitBreach(struct Section *s, int daily[DAYS], int *badDay, int *wouldBe)
{
    int adds[DAYS] = {0}, m, d;

    for (m = 0; m < s->meetingCount; m++) adds[s->meets[m].day]++;
    for (d = 0; d < DAYS; d++) {
        if (adds[d] > 0 && daily[d] + adds[d] > MAX_PER_DAY) {
            *badDay = d;
            *wouldBe = daily[d] + adds[d];
            return 1;
        }
    }
    return 0;
}

float planCredits(struct Section cat[], int catCount, int plan[], int planCount)
{
    int   i, idx;
    float total = 0.0f;

    for (i = 0; i < planCount; i++) {
        idx = findSectionById(cat, catCount, plan[i]);
        if (idx >= 0) total += cat[idx].credit;
    }
    return total;
}


int sectionAcceptable(struct Section *s, int grid[DAYS][PERIODS],
                      int daily[DAYS], float credits)
{
    int a, b, c;

    if (s->enrolled >= s->capacity)         return 0;   /* seats     */
    if (credits + s->credit > MAX_CREDIT)   return 0;   /* credits   */
    if (findClash(s, grid, &a, &b, &c))     return 0;   /* clash     */
    if (dailyLimitBreach(s, daily, &a, &b)) return 0;   /* day load  */
    return 1;
}


int suggestAlternative(struct Section cat[], int catCount, int index,
                       int grid[DAYS][PERIODS], int daily[DAYS], float credits)
{
    int i, found = 0, idx[MAX_SECTIONS];

    printf("  Searching for another section of %s that fits...\n\n",
           cat[index].courseCode);

    for (i = 0; i < catCount; i++) {
        if (i == index) continue;
        if (strcmp(cat[i].courseCode, cat[index].courseCode) != 0) continue;
        if (sectionAcceptable(&cat[i], grid, daily, credits)) idx[found++] = i;
    }

    if (found > 0) {
        printf("  ALTERNATIVE SECTIONS THAT FIT YOUR ROUTINE:\n");
        showSections(cat, idx, found);
        printf("  Every section above has seats, does not clash, keeps you\n");
        printf("  within %.1f credits and within %d classes on any day.\n",
               MAX_CREDIT, MAX_PER_DAY);
        printf("  Enter one of those IDs instead.\n");
    } else {
        printf("  No other section of %s satisfies all the rules.\n",
               cat[index].courseCode);
        printf("  Finish with 0, or choose a different course.\n");
    }
    return found;
}


void seedSection(struct Section cat[], int *count, int id, const char *code,
                 const char *title, int sectionNo, float credit,
                 const char *faculty, const char *room,
                 int capacity, int enrolled,
                 int d1, int p1, int d2, int p2, int d3, int p3)
{
    struct Section *s = &cat[*count];

    s->id = id;
    strcpy(s->courseCode,  code);
    strcpy(s->courseTitle, title);
    s->sectionNo = sectionNo;
    s->credit    = credit;
    strcpy(s->faculty, faculty);
    strcpy(s->room,    room);
    s->capacity     = capacity;
    s->enrolled     = enrolled;
    s->meetingCount = 0;

    if (p1 >= 0) { s->meets[s->meetingCount].day = d1;
                   s->meets[s->meetingCount++].period = p1; }
    if (p2 >= 0) { s->meets[s->meetingCount].day = d2;
                   s->meets[s->meetingCount++].period = p2; }
    if (p3 >= 0) { s->meets[s->meetingCount].day = d3;
                   s->meets[s->meetingCount++].period = p3; }

    (*count)++;
}

void seedCatalog(struct Section cat[], int *count)
{
    *count = 0;
  
    seedSection(cat, count,  1, "CSE103", "Structured Programming",  1, 3.0f, "KMA", "AB4-701", 40, 38,  0, 0,  2, 0, -1, -1);
    seedSection(cat, count,  2, "CSE103", "Structured Programming",  2, 3.0f, "MRH", "AB4-702", 40, 40,  1, 2,  3, 2, -1, -1);
    seedSection(cat, count,  3, "MAT101", "Differential Calculus",   1, 3.0f, "TBA", "AB3-501", 35, 30,  0, 0,  2, 0, -1, -1);
    seedSection(cat, count,  4, "MAT101", "Differential Calculus",   2, 3.0f, "NUH", "AB3-502", 35, 12,  1, 0,  3, 0, -1, -1);
    seedSection(cat, count,  5, "ENG101", "Basic English",           1, 3.0f, "RAB", "AB2-301", 30, 14,  0, 1,  2, 1, -1, -1);
    seedSection(cat, count,  6, "ENG101", "Basic English",           2, 3.0f, "FAT", "AB2-302", 30, 10,  1, 1,  3, 1, -1, -1);
    seedSection(cat, count,  7, "PHY105", "Physics I",               1, 4.0f, "ZIA", "AB5-901", 25, 15,  0, 2,  2, 2,  4,  2);
    seedSection(cat, count,  8, "PHY105", "Physics I",               2, 4.0f, "HAQ", "AB5-902", 25,  9,  1, 3,  3, 3,  4,  3);
    seedSection(cat, count,  9, "CHE101", "Chemistry I",             1, 3.0f, "ISL", "AB1-101", 50, 22,  0, 3,  2, 3, -1, -1);
    seedSection(cat, count, 10, "CHE101", "Chemistry I",             2, 3.0f, "RUM", "AB1-102", 50, 18,  1, 4,  3, 4, -1, -1);
}


void showPeriodLegend(void)
{
    int p;

    for (p = 0; p < PERIODS; p++) {
        if (p % 3 == 0) printf("%s", p == 0 ? "Periods: " : "         ");
        printf(" P%d %s ", p + 1, PERIOD_TIME[p]);
        if (p % 3 == 2) printf("\n");
    }
}
void showCatalogue(struct Section cat[], int catCount, int plan[], int planCount)
{
    int idx[MAX_SECTIONS], i, n;

    printf("\n=============== AVAILABLE COURSE SECTIONS ===============\n");
    for (i = 0; i < catCount; i++) idx[i] = i;
    showSections(cat, idx, catCount);
    showPeriodLegend();

    printf("\nYour routine : %d course(s), %.1f of %.1f credit(s)",
           planCount, planCredits(cat, catCount, plan, planCount), MAX_CREDIT);
    if (planCount == 0) {
        printf("   (empty)\n");
        return;
    }
    printf("\n");
    n = registeredIndexes(cat, catCount, plan, planCount, idx);
    printf("Registered   : ");
    for (i = 0; i < n; i++)
        printf("%s(sec %d)%s", cat[idx[i]].courseCode, cat[idx[i]].sectionNo,
               i == n - 1 ? "\n" : ", ");
}

void explainClash(struct Section cat[], int index, int cDay, int cPeriod, int cOwner)
{
    printf("*** REGISTRATION REJECTED - TIME CLASH ***\n\n");
    printf("  %s section %d meets on %s in Period %d (%s),\n",
           cat[index].courseCode, cat[index].sectionNo,
           DAY_NAME[cDay], cPeriod + 1, PERIOD_TIME[cPeriod]);
    printf("  but you already have %s section %d in that exact period\n",
           cat[cOwner].courseCode, cat[cOwner].sectionNo);
    printf("  (room %s, %s).\n\n  Your routine was NOT changed.\n\n",
           cat[cOwner].room, cat[cOwner].faculty);
}


void explainDailyLimit(int badDay, int have, int wouldBe)
{
    printf("*** REGISTRATION REJECTED - DAILY CLASS LIMIT ***\n\n");
    printf("  There is NO time clash: every period this section needs\n");
    printf("  is free in your routine.\n\n");
    printf("  But %s already has %d class meeting(s), and this section\n",
           DAY_NAME[badDay], have);
    printf("  would make it %d. The maximum is %d class meetings on any\n",
           wouldBe, MAX_PER_DAY);
    printf("  single day.\n\n  Your routine was NOT changed.\n\n");
}


int attemptRegistration(struct Section cat[], int catCount,
                        int plan[], int *planCount, int id)
{
    int   grid[DAYS][PERIODS], daily[DAYS];
    int   index, other, cDay, cPeriod, cOwner, badDay, wouldBe;
    float current, after;

    printf("\n############### SECTION ID %d SELECTED ###############\n", id);


    index = findSectionById(cat, catCount, id);
    if (index < 0) {
        printf("REJECTED: no section exists with ID %d.\n", id);
        printf("Choose an ID from the catalogue above.\n");
        return 0;
    }
    printf("\nYou selected:\n");
    showSections(cat, &index, 1);
    printf("\n");

    if (*planCount >= MAX_PLAN) {
        printf("REJECTED: you already have %d courses, the maximum.\n", MAX_PLAN);
        return 0;
    }

    
    if (planPosition(plan, *planCount, id) >= 0) {
        printf("REJECTED: this exact section is already in your routine.\n");
        return 0;
    }

    
    other = sameCourseInPlan(cat, catCount, plan, *planCount, index);
    if (other >= 0) {
        printf("REJECTED: you are already registered in %s section %d.\n",
               cat[other].courseCode, cat[other].sectionNo);
        printf("A student cannot take the same course twice.\n");
        return 0;
    }

    
    if (cat[index].enrolled >= cat[index].capacity) {
        printf("REJECTED: this section is full (%d/%d seats taken).\n",
               cat[index].enrolled, cat[index].capacity);
        printf("Try another section of %s.\n", cat[index].courseCode);
        return 0;
    }

   
    current = planCredits(cat, catCount, plan, *planCount);
    after   = current + cat[index].credit;
    if (after > MAX_CREDIT) {
        printf("REJECTED: credit limit exceeded.\n");
        printf("  Current credits : %.1f\n  New course      : %.1f\n",
               current, cat[index].credit);
        printf("  Result          : %.1f\n  Maximum allowed : %.1f\n",
               after, MAX_CREDIT);
        return 0;
    }


    buildGrid(cat, catCount, plan, *planCount, grid, daily);

  
    if (findClash(&cat[index], grid, &cDay, &cPeriod, &cOwner)) {
        explainClash(cat, index, cDay, cPeriod, cOwner);
        suggestAlternative(cat, catCount, index, grid, daily, current);
        return 0;
    }

    
    if (dailyLimitBreach(&cat[index], daily, &badDay, &wouldBe)) {
        explainDailyLimit(badDay, daily[badDay], wouldBe);
        suggestAlternative(cat, catCount, index, grid, daily, current);
        return 0;
    }

    plan[(*planCount)++] = id;                   
    cat[index].enrolled++;
    printf("REGISTERED SUCCESSFULLY.\n");
    printf("  %s section %d added to your routine.\n",
           cat[index].courseCode, cat[index].sectionNo);
    printf("  Credits : %.1f of %.1f allowed.\n", after, MAX_CREDIT);
    printf("  Courses : %d of %d.\n", *planCount, MAX_PLAN);
    return 1;
}


void printRoutineGrid(struct Section cat[], int grid[DAYS][PERIODS],
                      int daily[DAYS])
{
    int d, p;

    printf("\n+-----+-------------+--------+--------+--------+--------+--------+\n");
    printf("| P   | Time        |");
    for (d = 0; d < DAYS; d++) printf(" %-6s |", DAY_NAME[d]);
    printf("\n+-----+-------------+--------+--------+--------+--------+--------+\n");
    for (p = 0; p < PERIODS; p++) {
        printf("| P%-2d | %-11s |", p + 1, PERIOD_TIME[p]);
        for (d = 0; d < DAYS; d++)
            if (grid[d][p] == FREE) printf(" %-6s |", "-");
            else                    printf(" %-6.6s |", cat[grid[d][p]].courseCode);
        printf("\n");
    }
    printf("+-----+-------------+--------+--------+--------+--------+--------+\n");
    printf("|     | Classes/day |");
    for (d = 0; d < DAYS; d++) printf(" %d of %d |", daily[d], MAX_PER_DAY);
    printf("\n+-----+-------------+--------+--------+--------+--------+--------+\n");
}

void printRoutineSummary(struct Section cat[], int catCount, int plan[],
                         int planCount, int daily[DAYS])
{
    int d, busy = 0, activeDays = 0;

    for (d = 0; d < DAYS; d++) {
        busy += daily[d];
        if (daily[d] > 0) activeDays++;
    }
    printf("\n------------------------ ROUTINE SUMMARY "
           "-------------------------\n");
    printf("  Courses registered : %d of %d\n", planCount, MAX_PLAN);
    printf("  Total credits      : %.1f of %.1f allowed\n",
           planCredits(cat, catCount, plan, planCount), MAX_CREDIT);
    printf("  Occupied periods   : %d of %d  (%d days x %d periods)\n",
           busy, DAYS * PERIODS, DAYS, PERIODS);
    printf("  Free periods       : %d\n", DAYS * PERIODS - busy);
    printf("  Days with classes  : %d of %d\n", activeDays, DAYS);
    printf("  Daily class load (maximum %d per day)\n", MAX_PER_DAY);
    for (d = 0; d < DAYS; d++)
        printf("    %-4s : %d of %d%s\n", DAY_NAME[d], daily[d], MAX_PER_DAY,
               daily[d] >= MAX_PER_DAY ? "   <-- day is full" : "");
    printf("------------------------------------------"
           "------------------------\n");
    printf("NOTE: period clock times are derived from the 08:30 start, "
           "90-minute\nclasses and 10-minute breaks, and are provisional "
           "until checked\nagainst the officially published routine.\n");
}


void showRoutine(struct Section cat[], int catCount, int plan[], int planCount)
{
    int grid[DAYS][PERIODS], daily[DAYS], idx[MAX_PLAN], n;

    printf("\n================== MY WEEKLY ROUTINE ==================\n");
    if (planCount == 0) {
        printf("Your routine is empty - no section was registered.\n");
        return;
    }
    buildGrid(cat, catCount, plan, planCount, grid, daily);
    printRoutineGrid(cat, grid, daily);

    printf("\nRegistered courses:\n");
    n = registeredIndexes(cat, catCount, plan, planCount, idx);
    showSections(cat, idx, n);

    printRoutineSummary(cat, catCount, plan, planCount, daily);
}



void printWelcome(void)
{
    printf("\n==============================================================\n");
    printf("        CRAS - COURSE ROUTINE ADVISING SYSTEM\n");
    printf("   Clash detection, daily load control, section advising\n");
    printf("   CSE103 - Structured Programming - Final Project\n");
    printf("==============================================================\n");
    printf("Pick a course by typing its Section ID from the catalogue.\n");
    printf("Rules enforced: max %.1f credits, max %d classes on any one day,\n",
           MAX_CREDIT, MAX_PER_DAY);
    printf("no two classes in the same period, one section per course.\n");
    printf("Enter %d at any time to finish and see your weekly routine.\n",
           FINISH);
}

void runSelectionSession(struct Section cat[], int catCount,
                         int plan[], int *planCount)
{
    char prompt[LINE_LEN];
    int  choice, registered = 0, rejected = 0;

    snprintf(prompt, sizeof prompt,
             "\nEnter a Section ID (1-%d) to register, or %d to finish: ",
             CATALOGUE_SIZE, FINISH);

    for (;;) {
        showCatalogue(cat, catCount, plan, *planCount);
        choice = readInt(prompt, FINISH, CATALOGUE_SIZE);

        if (choice == FINISH) {
            printf("\nCourse selection finished. "
                   "%d registered, %d attempt(s) rejected.\n",
                   registered, rejected);
            return;
        }
        if (attemptRegistration(cat, catCount, plan, planCount, choice))
            registered++;
        else
            rejected++;

        if (*planCount >= MAX_PLAN) {
            printf("\nYou have reached the %d-course maximum. "
                   "Finishing selection.\n", MAX_PLAN);
            return;
        }
    }
}

int main(void)
{
    struct Section catalog[MAX_SECTIONS];
    int catCount = 0, plan[MAX_PLAN], planCount = 0;

    printWelcome();

    seedCatalog(catalog, &catCount);        
    planCount = 0;                          

    runSelectionSession(catalog, catCount, plan, &planCount);
    showRoutine(catalog, catCount, plan, planCount);

    printf("\nThank you for using CRAS. Goodbye.\n\n");
    return 0;
}
