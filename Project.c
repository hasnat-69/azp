#include <stdio.h>
#include <string.h>

#define MAX_LOC 20
#define MAX_TEAM 10
#define MAX_EMERGENCY 20
#define INF 999999

/* ---------------- DATA STRUCTURES ---------------- */

typedef struct {
    char name[30];
} Location;

typedef struct {
    char id[10];
    char type[20];
    int location;
    int available;
} Team;

typedef struct {
    char id[10];
    char type[20];
    int location;
    int severity;
    int people;
    int handled;
} Emergency;


/* ---------------- GLOBAL VARIABLES ---------------- */

Location locations[MAX_LOC];
Team teams[MAX_TEAM];
Emergency emergencies[MAX_EMERGENCY];

int graph[MAX_LOC][MAX_LOC];

int locationCount = 0;
int teamCount = 0;
int emergencyCount = 0;


/* ---------------- FUNCTION DECLARATION ---------------- */

void saveData();
void loadData();


/* ---------------- FIND LOCATION ---------------- */

int findLocation(char name[]) {

    int i;

    for (i = 0; i < locationCount; i++) {

        if (strcmp(locations[i].name, name) == 0)
            return i;
    }

    return -1;
}


/* ---------------- ADD LOCATION ---------------- */

void addLocation() {

    char name[30];

    if (locationCount >= MAX_LOC) {
        printf("Location limit reached.\n");
        return;
    }

    printf("Enter location name: ");
    scanf("%29s", name);

    if (findLocation(name) != -1) {
        printf("Location already exists.\n");
        return;
    }

    strcpy(locations[locationCount].name, name);

    locationCount++;

    printf("Location added successfully.\n");

    /* Save immediately */
    saveData();
}


/* ---------------- ADD ROAD ---------------- */

void addRoad() {

    char a[30], b[30];
    int x, y, cost;

    if (locationCount < 2) {
        printf("Add at least two locations first.\n");
        return;
    }

    printf("Enter first location: ");
    scanf("%29s", a);

    printf("Enter second location: ");
    scanf("%29s", b);

    x = findLocation(a);
    y = findLocation(b);

    if (x == -1 || y == -1) {
        printf("Invalid location.\n");
        return;
    }

    if (x == y) {
        printf("Cannot connect a location to itself.\n");
        return;
    }

    printf("Enter travel time: ");
    scanf("%d", &cost);

    if (cost <= 0) {
        printf("Travel time must be positive.\n");
        return;
    }

    graph[x][y] = cost;
    graph[y][x] = cost;

    printf("Road added successfully.\n");

    /* Save immediately */
    saveData();
}


/* ---------------- ADD RESCUE TEAM ---------------- */

void addTeam() {

    char id[10], type[20], location[30];
    int loc, i;

    if (teamCount >= MAX_TEAM) {
        printf("Team limit reached.\n");
        return;
    }

    printf("Enter team ID: ");
    scanf("%9s", id);

    /* Duplicate ID check */

    for (i = 0; i < teamCount; i++) {

        if (strcmp(teams[i].id, id) == 0) {

            printf("Team ID already exists.\n");
            return;
        }
    }

    printf("Enter team type: ");
    scanf("%19s", type);

    printf("Enter team location: ");
    scanf("%29s", location);

    loc = findLocation(location);

    if (loc == -1) {

        printf("Location does not exist.\n");
        return;
    }

    strcpy(teams[teamCount].id, id);
    strcpy(teams[teamCount].type, type);

    teams[teamCount].location = loc;
    teams[teamCount].available = 1;

    teamCount++;

    printf("Rescue team added successfully.\n");

    /* Save immediately */
    saveData();
}


/* ---------------- ADD EMERGENCY ---------------- */

void addEmergency() {

    char id[10], type[20], location[30];
    int loc, i;

    if (emergencyCount >= MAX_EMERGENCY) {

        printf("Emergency limit reached.\n");
        return;
    }

    printf("Enter emergency ID: ");
    scanf("%9s", id);


    /* Duplicate ID check */

    for (i = 0; i < emergencyCount; i++) {

        if (strcmp(emergencies[i].id, id) == 0) {

            printf("Emergency ID already exists.\n");
            return;
        }
    }


    printf("Enter emergency type: ");
    scanf("%19s", type);


    printf("Enter emergency location: ");
    scanf("%29s", location);


    loc = findLocation(location);

    if (loc == -1) {

        printf("Location does not exist.\n");
        return;
    }


    printf("Enter severity (1-5): ");

    scanf("%d",
          &emergencies[emergencyCount].severity);


    if (emergencies[emergencyCount].severity < 1 ||
        emergencies[emergencyCount].severity > 5) {

        printf("Severity must be between 1 and 5.\n");
        return;
    }


    printf("Enter affected people: ");

    scanf("%d",
          &emergencies[emergencyCount].people);


    if (emergencies[emergencyCount].people < 0) {

        printf("Invalid number of people.\n");
        return;
    }


    strcpy(emergencies[emergencyCount].id, id);

    strcpy(emergencies[emergencyCount].type, type);

    emergencies[emergencyCount].location = loc;

    emergencies[emergencyCount].handled = 0;

    emergencyCount++;


    printf("Emergency reported successfully.\n");

    /* Save immediately */
    saveData();
}


/* ==================================================
   GREEDY ALGORITHM
   Calculate emergency priority
   ================================================== */

int priority(Emergency e) {

    /*
       Higher severity = higher priority.

       Number of affected people
       also increases priority.
    */

    return e.severity * 10 + e.people;
}


/* ---------------- FIND HIGHEST PRIORITY ---------------- */

int highestPriorityEmergency() {

    int i;

    int best = -1;

    int bestScore = -1;


    for (i = 0; i < emergencyCount; i++) {

        if (!emergencies[i].handled) {

            int score =
                priority(emergencies[i]);


            if (score > bestScore) {

                bestScore = score;

                best = i;
            }
        }
    }


    return best;
}


/* ==================================================
   DIJKSTRA ALGORITHM
   Find shortest route between locations
   ================================================== */

int dijkstra(int source,
             int destination,
             int path[]) {

    int distance[MAX_LOC];

    int visited[MAX_LOC];

    int parent[MAX_LOC];

    int i, j;

    int current;

    int minDistance;


    /* Initialization */

    for (i = 0; i < locationCount; i++) {

        distance[i] = INF;

        visited[i] = 0;

        parent[i] = -1;
    }


    distance[source] = 0;


    /* Main Dijkstra loop */

    for (i = 0; i < locationCount; i++) {

        current = -1;

        minDistance = INF;


        /* Find nearest unvisited location */

        for (j = 0; j < locationCount; j++) {

            if (!visited[j] &&
                distance[j] < minDistance) {

                minDistance = distance[j];

                current = j;
            }
        }


        /* No reachable location */

        if (current == -1)
            break;


        visited[current] = 1;


        /* Update neighbors */

        for (j = 0; j < locationCount; j++) {

            if (graph[current][j] > 0 &&
                !visited[j]) {

                int newDistance =
                    distance[current]
                    + graph[current][j];


                if (newDistance < distance[j]) {

                    distance[j] = newDistance;

                    parent[j] = current;
                }
            }
        }
    }


    /* Destination unreachable */

    if (distance[destination] == INF)
        return -1;


    /* Build path */

    {
        int temp[MAX_LOC];

        int count = 0;

        int node = destination;


        while (node != -1) {

            temp[count++] = node;

            node = parent[node];
        }


        /* Reverse path */

        for (i = 0; i < count; i++) {

            path[i] =
                temp[count - i - 1];
        }


        path[count] = -1;
    }


    return distance[destination];
}


/* ---------------- DISPLAY ROUTE ---------------- */

void displayRoute(int path[]) {

    int i = 0;


    while (path[i] != -1) {

        printf("%s",
               locations[path[i]].name);


        if (path[i + 1] != -1)
            printf(" -> ");


        i++;
    }


    printf("\n");
}


/* ---------------- DISPLAY TEAMS ---------------- */

void displayTeams() {

    int i;


    printf("\n");
    printf("========== RESCUE TEAMS ==========\n");


    if (teamCount == 0) {

        printf("No teams available.\n");

        return;
    }


    for (i = 0; i < teamCount; i++) {

        printf("\nTeam ID : %s",
               teams[i].id);


        printf("\nType    : %s",
               teams[i].type);


        printf("\nLocation: %s",
               locations[
                   teams[i].location
               ].name);


        printf("\nStatus  : %s\n",
               teams[i].available
               ? "AVAILABLE"
               : "BUSY");
    }
}


/* ---------------- DISPLAY EMERGENCIES ---------------- */

void displayEmergencies() {

    int i;

    int found = 0;


    printf("\n");
    printf("========== EMERGENCY LIST ==========\n");


    for (i = 0; i < emergencyCount; i++) {

        if (!emergencies[i].handled) {

            found = 1;


            printf("\nID       : %s",
                   emergencies[i].id);


            printf("\nType     : %s",
                   emergencies[i].type);


            printf("\nLocation : %s",
                   locations[
                       emergencies[i].location
                   ].name);


            printf("\nSeverity : %d",
                   emergencies[i].severity);


            printf("\nPeople   : %d",
                   emergencies[i].people);


            printf("\nPriority : %d\n",
                   priority(emergencies[i]));
        }
    }


    if (!found)
        printf("No waiting emergencies.\n");
}


/* ==================================================
   RESCUE DEPLOYMENT
   Greedy + Dijkstra
   ================================================== */

void deployRescueTeam() {

    int emergencyIndex;

    int bestTeam = -1;

    int bestDistance = INF;

    int i;

    int path[MAX_LOC];


    /* Step 1:
       Find highest priority emergency
    */

    emergencyIndex =
        highestPriorityEmergency();


    if (emergencyIndex == -1) {

        printf("\nNo emergency is waiting.\n");

        return;
    }


    /* Step 2:
       Find nearest available team
    */

    for (i = 0; i < teamCount; i++) {

        if (teams[i].available) {

            int tempPath[MAX_LOC];


            int distance =
                dijkstra(
                    teams[i].location,
                    emergencies[
                        emergencyIndex
                    ].location,
                    tempPath
                );


            if (distance != -1 &&
                distance < bestDistance) {

                bestDistance = distance;

                bestTeam = i;
            }
        }
    }


    /* No team can reach emergency */

    if (bestTeam == -1) {

        printf("\n");
        printf("====================================\n");
        printf("       DEPLOYMENT FAILED\n");
        printf("====================================\n");


        printf("Emergency: %s\n",
               emergencies[
                   emergencyIndex
               ].id);


        printf("Reason: No available team can reach\n");

        printf("the emergency location.\n");

        printf("Emergency remains in waiting list.\n");


        return;
    }


    /* Find final route */

    dijkstra(
        teams[bestTeam].location,
        emergencies[emergencyIndex].location,
        path
    );


    /* Display result */

    printf("\n");
    printf("====================================\n");
    printf("       RESCUE DEPLOYMENT\n");
    printf("====================================\n");


    printf("Emergency ID : %s\n",
           emergencies[emergencyIndex].id);


    printf("Emergency Type: %s\n",
           emergencies[emergencyIndex].type);


    printf("Location     : %s\n",
           locations[
               emergencies[
                   emergencyIndex
               ].location
           ].name);


    printf("Severity     : %d\n",
           emergencies[
               emergencyIndex
           ].severity);


    printf("Affected     : %d people\n",
           emergencies[
               emergencyIndex
           ].people);


    printf("Priority     : %d\n",
           priority(
               emergencies[
                   emergencyIndex
               ]
           ));


    printf("\nAssigned Team: %s\n",
           teams[bestTeam].id);


    printf("Team Type    : %s\n",
           teams[bestTeam].type);


    printf("Route        : ");

    displayRoute(path);


    printf("Travel Time  : %d minutes\n",
           bestDistance);


    printf("\nStatus: TEAM DEPLOYED\n");


    printf("====================================\n");


    /* Update system */

    teams[bestTeam].available = 0;

    emergencies[emergencyIndex].handled = 1;


    /* Save updated data */

    saveData();
}


/* ---------------- RELEASE TEAM ---------------- */

void releaseTeam() {

    char id[10];

    int i;


    printf("Enter team ID to make available: ");

    scanf("%9s", id);


    for (i = 0; i < teamCount; i++) {

        if (strcmp(
                teams[i].id,
                id
            ) == 0) {


            teams[i].available = 1;


            printf("Team %s is now available.\n",
                   id);


            /* Save updated data */

            saveData();


            return;
        }
    }


    printf("Team not found.\n");
}


/* ---------------- DISPLAY MAP ---------------- */

void displayMap() {

    int i, j;


    printf("\n");
    printf("========== ROAD NETWORK ==========\n");


    for (i = 0; i < locationCount; i++) {

        printf("\n%s: ",
               locations[i].name);


        for (j = 0; j < locationCount; j++) {

            if (graph[i][j] > 0) {

                printf(
                    "%s(%d min) ",
                    locations[j].name,
                    graph[i][j]
                );
            }
        }
    }


    printf("\n");
}


/* ==================================================
   COMPARE TWO STRATEGIES
   ================================================== */

void compareStrategies() {

    int priorityIndex;

    int nearestIndex = -1;

    int nearestDistance = INF;

    int i;


    if (emergencyCount == 0) {

        printf("No emergencies available.\n");

        return;
    }


    /* Strategy 1:
       Highest priority
    */

    priorityIndex =
        highestPriorityEmergency();


    /* Strategy 2:
       Nearest emergency
    */

    for (i = 0; i < teamCount; i++) {

        if (teams[i].available) {

            int j;


            for (j = 0;
                 j < emergencyCount;
                 j++) {


                if (!emergencies[j].handled) {

                    int path[MAX_LOC];


                    int distance =
                        dijkstra(
                            teams[i].location,
                            emergencies[j].location,
                            path
                        );


                    if (distance != -1 &&
                        distance < nearestDistance) {

                        nearestDistance = distance;

                        nearestIndex = j;
                    }
                }
            }


            break;
        }
    }


    printf("\n");
    printf("====================================\n");
    printf("       STRATEGY COMPARISON\n");
    printf("====================================\n");


    /* Priority strategy */

    if (priorityIndex != -1) {

        printf("\nGREEDY PRIORITY STRATEGY\n");


        printf("Emergency: %s\n",
               emergencies[
                   priorityIndex
               ].id);


        printf("Priority: %d\n",
               priority(
                   emergencies[
                       priorityIndex
                   ]
               ));


        printf("Reason: Handles the most critical\n");

        printf("emergency first.\n");
    }


    /* Nearest strategy */

    if (nearestIndex != -1) {

        printf("\nNEAREST-FIRST STRATEGY\n");


        printf("Emergency: %s\n",
               emergencies[
                   nearestIndex
               ].id);


        printf("Travel Time: %d minutes\n",
               nearestDistance);


        printf("Reason: Chooses the closest emergency.\n");
    }


    printf("\nRECOMMENDED:\n");

    printf("GREEDY PRIORITY + DIJKSTRA\n");


    printf("\nReason:\n");

    printf("Human safety is more important than\n");

    printf("only choosing the nearest location.\n");


    printf("====================================\n");
}


/* ==================================================
   SAVE DATA TO TEXT FILE
   ================================================== */

void saveData() {

    FILE *file;

    int i, j;


    /*
       "w" means:
       create a new file or overwrite old data.
    */

    file = fopen("rescue_data.txt", "w");


    if (file == NULL) {

        printf("\nERROR: Could not create rescue_data.txt\n");

        return;
    }


    /* Save counts */

    fprintf(
        file,
        "%d %d %d\n",
        locationCount,
        teamCount,
        emergencyCount
    );


    /* Save locations */

    for (i = 0; i < locationCount; i++) {

        fprintf(
            file,
            "%s\n",
            locations[i].name
        );
    }


    /* Save teams */

    for (i = 0; i < teamCount; i++) {

        fprintf(
            file,
            "%s %s %d %d\n",
            teams[i].id,
            teams[i].type,
            teams[i].location,
            teams[i].available
        );
    }


    /* Save emergencies */

    for (i = 0; i < emergencyCount; i++) {

        fprintf(
            file,
            "%s %s %d %d %d %d\n",
            emergencies[i].id,
            emergencies[i].type,
            emergencies[i].location,
            emergencies[i].severity,
            emergencies[i].people,
            emergencies[i].handled
        );
    }


    /* Save road network */

    for (i = 0; i < locationCount; i++) {

        for (j = 0; j < locationCount; j++) {

            fprintf(
                file,
                "%d ",
                graph[i][j]
            );
        }

        fprintf(file, "\n");
    }


    fclose(file);


    printf("\n[Data saved to rescue_data.txt]\n");
}


/* ==================================================
   LOAD DATA FROM TEXT FILE
   ================================================== */

void loadData() {

    FILE *file;

    int i, j;


    file = fopen(
        "rescue_data.txt",
        "r"
    );


    /* File does not exist */

    if (file == NULL) {

        printf("\nNo previous data found.\n");

        printf("Starting with empty system.\n");

        return;
    }


    /* Load counts */

    if (fscanf(
            file,
            "%d %d %d",
            &locationCount,
            &teamCount,
            &emergencyCount
        ) != 3) {


        printf("\nData file is empty or damaged.\n");


        fclose(file);


        locationCount = 0;

        teamCount = 0;

        emergencyCount = 0;


        return;
    }


    /* Safety check */

    if (locationCount < 0 ||
        locationCount > MAX_LOC ||
        teamCount < 0 ||
        teamCount > MAX_TEAM ||
        emergencyCount < 0 ||
        emergencyCount > MAX_EMERGENCY) {


        printf("\nInvalid data in file.\n");


        fclose(file);


        locationCount = 0;

        teamCount = 0;

        emergencyCount = 0;


        return;
    }


    /* Load locations */

    for (i = 0;
         i < locationCount;
         i++) {

        fscanf(
            file,
            "%29s",
            locations[i].name
        );
    }


    /* Load teams */

    for (i = 0;
         i < teamCount;
         i++) {

        fscanf(
            file,
            "%9s %19s %d %d",
            teams[i].id,
            teams[i].type,
            &teams[i].location,
            &teams[i].available
        );
    }


    /* Load emergencies */

    for (i = 0;
         i < emergencyCount;
         i++) {

        fscanf(
            file,
            "%9s %19s %d %d %d %d",
            emergencies[i].id,
            emergencies[i].type,
            &emergencies[i].location,
            &emergencies[i].severity,
            &emergencies[i].people,
            &emergencies[i].handled
        );
    }


    /* Load road network */

    for (i = 0;
         i < locationCount;
         i++) {

        for (j = 0;
             j < locationCount;
             j++) {

            fscanf(
                file,
                "%d",
                &graph[i][j]
            );
        }
    }


    fclose(file);


    printf("\n");
    printf("====================================\n");

    printf(" Previous data loaded successfully!\n");

    printf(" Locations    : %d\n",
           locationCount);

    printf(" Rescue Teams : %d\n",
           teamCount);

    printf(" Emergencies  : %d\n",
           emergencyCount);

    printf("====================================\n");
}


/* ==================================================
   MAIN FUNCTION
   ================================================== */

int main() {

    int i, j;

    int choice;


    /* Initialize graph */

    for (i = 0;
         i < MAX_LOC;
         i++) {

        for (j = 0;
             j < MAX_LOC;
             j++) {

            graph[i][j] = 0;
        }
    }


    /* Load previous saved data */

    loadData();


    /* Main menu */

    while (1) {

        printf("\n\n");

        printf("========================================\n");

        printf("     RESCUE TEAM DEPLOYMENT SYSTEM\n");

        printf("========================================\n");


        printf("1. Add Location\n");

        printf("2. Add Road\n");

        printf("3. Add Rescue Team\n");

        printf("4. Report Emergency\n");

        printf("5. Display Road Network\n");

        printf("6. Display Rescue Teams\n");

        printf("7. Display Emergency List\n");

        printf("8. Deploy Rescue Team\n");

        printf("9. Compare Strategies\n");

        printf("10. Release Rescue Team\n");

        printf("0. Exit\n");


        printf("\nEnter choice: ");

        scanf("%d", &choice);


        switch (choice) {


            case 1:

                addLocation();

                break;


            case 2:

                addRoad();

                break;


            case 3:

                addTeam();

                break;


            case 4:

                addEmergency();

                break;


            case 5:

                displayMap();

                break;


            case 6:

                displayTeams();

                break;


            case 7:

                displayEmergencies();

                break;


            case 8:

                deployRescueTeam();

                break;


            case 9:

                compareStrategies();

                break;


            case 10:

                releaseTeam();

                break;


            case 0:

                /*
                   Save data before exit
                */

                saveData();

                printf("\nProgram terminated.\n");

                return 0;


            default:

                printf("Invalid choice.\n");
        }
    }


    return 0;
}