#include <iostream>
#include <cstring>
#include <iomanip>

using namespace std;

const int MAX_TEAMS = 50;
const int MAX_NAME = 50;
const int MAX_PLAYERS = 5;
const int HASH_SIZE = 101;
const int MAX_QUEUE = 50;
const int MAX_STACK = 100;
const int INF = 999999;

struct Player {
    int id;
    char nickname[MAX_NAME];
    char role[MAX_NAME];
};

struct Team {
    int id;
    char name[MAX_NAME];
    int win;
    int lose;
    int point;
    int playerCount;
    Player players[MAX_PLAYERS];
};

struct TeamNode {
    Team data;
    TeamNode *next;
};

struct HashNode {
    int teamId;
    TeamNode *teamRef;
    HashNode *next;
};

struct BSTNode {
    TeamNode *teamRef;
    BSTNode *left;
    BSTNode *right;
};

struct ActionStack {
    char actions[MAX_STACK][120];
    int top;
};

struct MatchQueue {
    int teamIds[MAX_QUEUE];
    int front;
    int rear;
    int count;
};

struct Graph {
    int teamIds[MAX_TEAMS];
    int matrix[MAX_TEAMS][MAX_TEAMS];
    int count;
};

TeamNode *head = NULL;
HashNode *hashTable[HASH_SIZE];
BSTNode *rankRoot = NULL;
ActionStack historyStack;
MatchQueue matchQueue;
Graph rivalryGraph;

int nextTeamId = 1;
int nextPlayerId = 1;

void pauseScreen() {
    cout << "\nTekan Enter untuk lanjut...";
    cin.ignore();
    cin.get();
}

void readLine(char target[], int size) {
    cin.getline(target, size);
    if (strlen(target) == 0) {
        cin.getline(target, size);
    }
}

void initSystem() {
    for (int i = 0; i < HASH_SIZE; i++) {
        hashTable[i] = NULL;
    }
    historyStack.top = -1;
    matchQueue.front = 0;
    matchQueue.rear = -1;
    matchQueue.count = 0;
    rivalryGraph.count = 0;
    for (int i = 0; i < MAX_TEAMS; i++) {
        rivalryGraph.teamIds[i] = -1;
        for (int j = 0; j < MAX_TEAMS; j++) {
            rivalryGraph.matrix[i][j] = 0;
        }
    }
}

void pushAction(const char action[]) {
    if (historyStack.top == MAX_STACK - 1) {
        for (int i = 1; i < MAX_STACK; i++) {
            strcpy(historyStack.actions[i - 1], historyStack.actions[i]);
        }
        historyStack.top = MAX_STACK - 2;
    }
    historyStack.top++;
    strcpy(historyStack.actions[historyStack.top], action);
}

void showHistory() {
    if (historyStack.top == -1) {
        cout << "\nBelum ada riwayat aksi.\n";
        return;
    }
    cout << "\n=== Stack Riwayat Aksi Sistem ===\n";
    for (int i = historyStack.top; i >= 0; i--) {
        cout << historyStack.top - i + 1 << ". " << historyStack.actions[i] << "\n";
    }
}

int hashFunction(int id) {
    return id % HASH_SIZE;
}

void insertHash(int teamId, TeamNode *teamRef) {
    int index = hashFunction(teamId);
    HashNode *newNode = new HashNode;
    newNode->teamId = teamId;
    newNode->teamRef = teamRef;
    newNode->next = hashTable[index];
    hashTable[index] = newNode;
}

TeamNode *searchHash(int teamId) {
    int index = hashFunction(teamId);
    HashNode *current = hashTable[index];
    while (current != NULL) {
        if (current->teamId == teamId) {
            return current->teamRef;
        }
        current = current->next;
    }
    return NULL;
}

void rebuildHashTable() {
    for (int i = 0; i < HASH_SIZE; i++) {
        HashNode *current = hashTable[i];
        while (current != NULL) {
            HashNode *trash = current;
            current = current->next;
            delete trash;
        }
        hashTable[i] = NULL;
    }
    TeamNode *current = head;
    while (current != NULL) {
        insertHash(current->data.id, current);
        current = current->next;
    }
}

int compareRank(TeamNode *a, TeamNode *b) {
    if (a->data.point != b->data.point) {
        return a->data.point - b->data.point;
    }
    if (a->data.win != b->data.win) {
        return a->data.win - b->data.win;
    }
    return b->data.id - a->data.id;
}

BSTNode *insertBST(BSTNode *root, TeamNode *teamRef) {
    if (root == NULL) {
        BSTNode *newNode = new BSTNode;
        newNode->teamRef = teamRef;
        newNode->left = NULL;
        newNode->right = NULL;
        return newNode;
    }
    if (compareRank(teamRef, root->teamRef) < 0) {
        root->left = insertBST(root->left, teamRef);
    } else {
        root->right = insertBST(root->right, teamRef);
    }
    return root;
}

void clearBST(BSTNode *root) {
    if (root == NULL) {
        return;
    }
    clearBST(root->left);
    clearBST(root->right);
    delete root;
}

void rebuildRankingBST() {
    clearBST(rankRoot);
    rankRoot = NULL;
    TeamNode *current = head;
    while (current != NULL) {
        rankRoot = insertBST(rankRoot, current);
        current = current->next;
    }
}

void showRankingDescending(BSTNode *root, int &rank) {
    if (root == NULL) {
        return;
    }
    showRankingDescending(root->right, rank);
    cout << setw(4) << rank << " | "
         << setw(3) << root->teamRef->data.id << " | "
         << setw(22) << left << root->teamRef->data.name << right << " | "
         << setw(3) << root->teamRef->data.win << " | "
         << setw(3) << root->teamRef->data.lose << " | "
         << setw(5) << root->teamRef->data.point << "\n";
    rank++;
    showRankingDescending(root->left, rank);
}

int countTeamsRecursive(TeamNode *node) {
    if (node == NULL) {
        return 0;
    }
    return 1 + countTeamsRecursive(node->next);
}

int getGraphIndex(int teamId) {
    for (int i = 0; i < rivalryGraph.count; i++) {
        if (rivalryGraph.teamIds[i] == teamId) {
            return i;
        }
    }
    return -1;
}

void addTeamToGraph(int teamId) {
    if (rivalryGraph.count >= MAX_TEAMS) {
        return;
    }
    rivalryGraph.teamIds[rivalryGraph.count] = teamId;
    rivalryGraph.count++;
}

void removeTeamFromGraph(int teamId) {
    int index = getGraphIndex(teamId);
    if (index == -1) {
        return;
    }
    for (int i = index; i < rivalryGraph.count - 1; i++) {
        rivalryGraph.teamIds[i] = rivalryGraph.teamIds[i + 1];
    }
    for (int i = index; i < rivalryGraph.count - 1; i++) {
        for (int j = 0; j < rivalryGraph.count; j++) {
            rivalryGraph.matrix[i][j] = rivalryGraph.matrix[i + 1][j];
        }
    }
    for (int j = index; j < rivalryGraph.count - 1; j++) {
        for (int i = 0; i < rivalryGraph.count - 1; i++) {
            rivalryGraph.matrix[i][j] = rivalryGraph.matrix[i][j + 1];
        }
    }
    rivalryGraph.count--;
}

void addRivalryEdge(int idA, int idB, int intensity) {
    int a = getGraphIndex(idA);
    int b = getGraphIndex(idB);
    if (a == -1 || b == -1 || a == b) {
        cout << "Tim tidak valid.\n";
        return;
    }
    rivalryGraph.matrix[a][b] = intensity;
    rivalryGraph.matrix[b][a] = intensity;
    pushAction("Menambahkan El Clasico / Rivalitas antar tim");
    cout << "Sejarah rivalitas berhasil ditambahkan.\n";
}

void showGraph() {
    if (rivalryGraph.count == 0) {
        cout << "\nBelum ada tim di graph.\n";
        return;
    }
    cout << "\n=== Graph Rivalitas Tim (El Clasico/Derby) ===\n";
    cout << "ID ";
    for (int i = 0; i < rivalryGraph.count; i++) {
        cout << setw(4) << rivalryGraph.teamIds[i];
    }
    cout << "\n";
    for (int i = 0; i < rivalryGraph.count; i++) {
        cout << setw(2) << rivalryGraph.teamIds[i] << " ";
        for (int j = 0; j < rivalryGraph.count; j++) {
            cout << setw(4) << rivalryGraph.matrix[i][j];
        }
        cout << "\n";
    }
}

void shortestRivalryPath(int startId) {
    int start = getGraphIndex(startId);
    if (start == -1) {
        cout << "Tim tidak ditemukan di graph.\n";
        return;
    }

    int distance[MAX_TEAMS];
    bool visited[MAX_TEAMS];
    for (int i = 0; i < rivalryGraph.count; i++) {
        distance[i] = INF;
        visited[i] = false;
    }
    distance[start] = 0;

    for (int step = 0; step < rivalryGraph.count; step++) {
        int nearest = -1;
        for (int i = 0; i < rivalryGraph.count; i++) {
            if (!visited[i] && (nearest == -1 || distance[i] < distance[nearest])) {
                nearest = i;
            }
        }
        if (nearest == -1 || distance[nearest] == INF) {
            break;
        }
        visited[nearest] = true;
        for (int i = 0; i < rivalryGraph.count; i++) {
            if (rivalryGraph.matrix[nearest][i] > 0 && !visited[i]) {
                int newDistance = distance[nearest] + rivalryGraph.matrix[nearest][i];
                if (newDistance < distance[i]) {
                    distance[i] = newDistance;
                }
            }
        }
    }

    cout << "\nJarak intensitas rivalitas terpendek dari Tim " << startId << ":\n";
    for (int i = 0; i < rivalryGraph.count; i++) {
        cout << "Ke Tim " << rivalryGraph.teamIds[i] << " = ";
        if (distance[i] == INF) {
            cout << "tidak memiliki sejarah rivalitas\n";
        } else {
            cout << distance[i] << " tingkat panasnya pertandingan\n";
        }
    }
}

void enqueueMatch(int teamId) {
    if (matchQueue.count == MAX_QUEUE) {
        cout << "Queue penuh.\n";
        return;
    }
    if (searchHash(teamId) == NULL) {
        cout << "Tim tidak ditemukan.\n";
        return;
    }
    matchQueue.rear = (matchQueue.rear + 1) % MAX_QUEUE;
    matchQueue.teamIds[matchQueue.rear] = teamId;
    matchQueue.count++;
    pushAction("Memasukkan tim ke Draft Pick Queue");
    cout << "Tim masuk antrian Matchmaking.\n";
}

int dequeueMatch() {
    if (matchQueue.count == 0) {
        return -1;
    }
    int teamId = matchQueue.teamIds[matchQueue.front];
    matchQueue.front = (matchQueue.front + 1) % MAX_QUEUE;
    matchQueue.count--;
    return teamId;
}

void processMatchmaking() {
    if (matchQueue.count < 2) {
        cout << "Butuh minimal 2 tim di antrian untuk memulai pertandingan.\n";
        return;
    }
    int idA = dequeueMatch();
    int idB = dequeueMatch();
    TeamNode *teamA = searchHash(idA);
    TeamNode *teamB = searchHash(idB);
    if (teamA == NULL || teamB == NULL) {
        cout << "Ada tim di antrian yang sudah tidak tersedia.\n";
        return;
    }
    cout << "\n=== WELCOME TO MOBILE LEGENDS! ===\n";
    cout << "Pertandingan Dimulai: " << teamA->data.name << " VS " << teamB->data.name << "\n";
    cout << "Masukkan pemenang (1 untuk " << teamA->data.name << ", 2 untuk " << teamB->data.name << ", 0 batal): ";
    int winner;
    cin >> winner;
    if (winner == 1) {
        teamA->data.win++;
        teamA->data.point += 3;
        teamB->data.lose++;
        cout << teamA->data.name << " Menghancurkan Base Lawan! VICTORY!\n";
    } else if (winner == 2) {
        teamB->data.win++;
        teamB->data.point += 3;
        teamA->data.lose++;
        cout << teamB->data.name << " Menghancurkan Base Lawan! VICTORY!\n";
    } else {
        cout << "Pertandingan dibatalkan (Invalid Match).\n";
        return;
    }
    rebuildRankingBST();
    pushAction("Menyelesaikan pertandingan dan update Standings (BST)");
}

void showQueue() {
    if (matchQueue.count == 0) {
        cout << "\nAntrian Matchmaking kosong.\n";
        return;
    }
    cout << "\n=== Antrian Matchmaking ===\n";
    for (int i = 0; i < matchQueue.count; i++) {
        int index = (matchQueue.front + i) % MAX_QUEUE;
        TeamNode *team = searchHash(matchQueue.teamIds[index]);
        cout << i + 1 << ". ID " << matchQueue.teamIds[index];
        if (team != NULL) {
            cout << " - " << team->data.name;
        }
        cout << "\n";
    }
}

void addTeam() {
    Team newTeam;
    newTeam.id = nextTeamId++;
    newTeam.win = 0;
    newTeam.lose = 0;
    newTeam.point = 0;

    cout << "\nNama Tim MLBB: ";
    cin.ignore();
    readLine(newTeam.name, MAX_NAME);

    newTeam.playerCount = 5;
    cout << "Jumlah pemain otomatis diset 5 (Format MLBB).\n";

    const char defaultRoles[5][MAX_NAME] = {"Jungler", "Roamer", "Mid Laner", "Gold Laner", "EXP Laner"};
    for (int i = 0; i < newTeam.playerCount; i++) {
        newTeam.players[i].id = nextPlayerId++;
        cout << "Nickname " << defaultRoles[i] << " : ";
        readLine(newTeam.players[i].nickname, MAX_NAME);
        strcpy(newTeam.players[i].role, defaultRoles[i]);
    }

    TeamNode *newNode = new TeamNode;
    newNode->data = newTeam;
    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
    } else {
        TeamNode *current = head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = newNode;
    }

    insertHash(newTeam.id, newNode);
    addTeamToGraph(newTeam.id);
    rebuildRankingBST();
    pushAction("Mendaftarkan tim baru ke MPL");
    cout << "Tim berhasil ditambahkan dengan ID " << newTeam.id << ".\n";
}

void showTeamDetail(TeamNode *team) {
    if (team == NULL) {
        cout << "Tim tidak ditemukan.\n";
        return;
    }
    cout << "\nID Tim   : " << team->data.id << "\n";
    cout << "Nama Tim : " << team->data.name << "\n";
    cout << "Menang   : " << team->data.win << " Match\n";
    cout << "Kalah    : " << team->data.lose << " Match\n";
    cout << "MPL Poin : " << team->data.point << "\n";
    cout << "Roster Pemain:\n";
    for (int i = 0; i < team->data.playerCount; i++) {
        cout << "  - [" << team->data.players[i].id << "] "
             << team->data.players[i].nickname << " (" << team->data.players[i].role << ")\n";
    }
}

void showAllTeams() {
    if (head == NULL) {
        cout << "\nBelum ada tim yang terdaftar.\n";
        return;
    }
    cout << "\n=== Daftar Tim Peserta Turnamen(Linked List) ===\n";
    TeamNode *current = head;
    while (current != NULL) {
        cout << "ID " << current->data.id << " | "
             << current->data.name << " | Poin: "
             << current->data.point << " | W-L: "
             << current->data.win << "-" << current->data.lose << "\n";
        current = current->next;
    }
    cout << "Total tim terdaftar: " << countTeamsRecursive(head) << "\n";
}

void deleteTeam() {
    cout << "\nMasukkan ID tim yang akan didiskualifikasi: ";
    int id;
    cin >> id;

    TeamNode *current = head;
    TeamNode *previous = NULL;
    while (current != NULL && current->data.id != id) {
        previous = current;
        current = current->next;
    }
    if (current == NULL) {
        cout << "Tim tidak ditemukan.\n";
        return;
    }
    if (previous == NULL) {
        head = current->next;
    } else {
        previous->next = current->next;
    }
    removeTeamFromGraph(id);
    delete current;
    rebuildHashTable();
    rebuildRankingBST();
    pushAction("Mendiskualifikasi tim dari turnamen");
    cout << "Tim berhasil dihapus dari sistem.\n";
}

void searchMenu() {
    cout << "\n1. Cari berdasarkan ID Tim (Hash Table - O(1))";
    cout << "\n2. Cari berdasarkan Nama Tim (Linear Search - O(n))";
    cout << "\nPilihan: ";
    int choice;
    cin >> choice;

    if (choice == 1) {
        cout << "Masukkan ID Tim: ";
        int id;
        cin >> id;
        showTeamDetail(searchHash(id));
    } else if (choice == 2) {
        char keyword[MAX_NAME];
        cout << "Masukkan nama tim: ";
        cin.ignore();
        readLine(keyword, MAX_NAME);
        TeamNode *current = head;
        bool found = false;
        while (current != NULL) {
            if (strstr(current->data.name, keyword) != NULL) {
                showTeamDetail(current);
                found = true;
            }
            current = current->next;
        }
        if (!found) {
            cout << "Tim tidak ditemukan.\n";
        }
    }
}

int copyTeamsToArray(Team arr[]) {
    int count = 0;
    TeamNode *current = head;
    while (current != NULL && count < MAX_TEAMS) {
        arr[count] = current->data;
        count++;
        current = current->next;
    }
    return count;
}

void showPlayerDirectoryAZ() {
    Player allPlayers[MAX_TEAMS * MAX_PLAYERS];
    char teamOfPlayer[MAX_TEAMS * MAX_PLAYERS][MAX_NAME]; 
    int pCount = 0;

    TeamNode* current = head;
    while (current != NULL) {
        for (int i = 0; i < current->data.playerCount; i++) {
            allPlayers[pCount] = current->data.players[i];
            strcpy(teamOfPlayer[pCount], current->data.name);
            pCount++;
        }
        current = current->next;
    }

    if (pCount == 0) {
        cout << "\nBelum ada pemain yang terdaftar.\n";
        return;
    }

    for (int i = 0; i < pCount - 1; i++) {
        int best = i;
        for (int j = i + 1; j < pCount; j++) {
            if (strcmp(allPlayers[j].nickname, allPlayers[best].nickname) < 0) {
                best = j;
            }
        }
        if (best != i) {
            Player tempP = allPlayers[i];
            allPlayers[i] = allPlayers[best];
            allPlayers[best] = tempP;
            
            char tempT[MAX_NAME];
            strcpy(tempT, teamOfPlayer[i]);
            strcpy(teamOfPlayer[i], teamOfPlayer[best]);
            strcpy(teamOfPlayer[best], tempT);
        }
    }

    cout << "\n=== Database Global Pemain (Scouting Roster A-Z) ===\n";
    cout << "No | Nickname             | Role       | Asal Tim\n";
    cout << "--------------------------------------------------------\n";
    for (int i = 0; i < pCount; i++) {
        cout << setw(2) << i + 1 << " | " 
             << setw(20) << left << allPlayers[i].nickname << right << " | " 
             << setw(10) << left << allPlayers[i].role << right << " | " 
             << teamOfPlayer[i] << "\n";
    }
    pushAction("Melihat Database Pemain dengan Sorting Abjad A-Z");
}

void showRankingBST() {
    if (rankRoot == NULL) {
        cout << "\nRanking kosong.\n";
        return;
    }
    int rank = 1;
    cout << "\n=== Standings dari Binary Search Tree ===\n";
    cout << "Rank | ID  | Nama Tim               | W   | L   | Poin\n";
    cout << "---------------------------------------------------------\n";
    showRankingDescending(rankRoot, rank);
}

void graphMenu() {
    cout << "\n1. Tambah sejarah rivalitas (El Clasico/Derby)";
    cout << "\n2. Tampilkan peta rivalitas (Adjacency Matrix)";
    cout << "\n3. Hitung jarak intensitas rivalitas terpendek";
    cout << "\nPilihan: ";
    int choice;
    cin >> choice;
    if (choice == 1) {
        int idA, idB, intensity;
        cout << "ID tim A: ";
        cin >> idA;
        cout << "ID tim B: ";
        cin >> idB;
        cout << "Intensitas rivalitas (1-10): ";
        cin >> intensity;
        if (intensity < 1) {
            intensity = 1;
        }
        if (intensity > 10) {
            intensity = 10;
        }
        addRivalryEdge(idA, idB, intensity);
    } else if (choice == 2) {
        showGraph();
    } else if (choice == 3) {
        int id;
        cout << "ID tim awal: ";
        cin >> id;
        shortestRivalryPath(id);
    }
}

void seedData() {
    Team samples[4];
    const char names[4][MAX_NAME] = {"RRQ Hoshi", "ONIC Esports", "EVOS Legends", "Geek Fam"};
    const char roles[5][MAX_NAME] = {"Jungler", "Roamer", "Mid Laner", "Gold Laner", "EXP Laner"};
    for (int i = 0; i < 4; i++) {
        samples[i].id = nextTeamId++;
        strcpy(samples[i].name, names[i]);
        
        samples[i].win = 0;
        samples[i].lose = 0;
        samples[i].point = 0;
        
        samples[i].playerCount = 5;
        for (int j = 0; j < 5; j++) {
            samples[i].players[j].id = nextPlayerId++;
            char nick[MAX_NAME];
            sprintf(nick, "Player%d%d", i + 1, j + 1);
            strcpy(samples[i].players[j].nickname, nick);
            strcpy(samples[i].players[j].role, roles[j]);
        }

        TeamNode *newNode = new TeamNode;
        newNode->data = samples[i];
        newNode->next = head;
        head = newNode;
        insertHash(samples[i].id, newNode);
        addTeamToGraph(samples[i].id);
    }
    
    addRivalryEdge(1, 3, 10); 
    addRivalryEdge(1, 2, 8);  
    addRivalryEdge(2, 4, 5);
    rebuildRankingBST();
}

void showMainMenu() {
    cout << "\n\n======================================================\n";
    cout << "  SISTEM MANAJEMEN TURNAMEN MOBILE LEGENDS \n";
    cout << "======================================================\n";
    cout << "1. Daftarkan Tim Baru\n";
    cout << "2. Tampilkan Daftar Tim (Linked List & Rekursif)\n";
    cout << "3. Cari Detail Tim (Hash Table / Linear Search)\n";
    cout << "4. Diskualifikasi/Hapus Tim\n";
    cout << "5. Masukkan Tim ke Antrian (Queue)\n";
    cout << "6. Mulai Pertandingan (Land of Dawn)\n";
    cout << "7. Tampilkan Antrian Matchmaking\n";
    cout << "8. Lihat Standings (Binary Search Tree)\n";
    cout << "9. Lihat Database Pemain (Scouting Roster A-Z)\n";
    cout << "10. Peta Sejarah Rivalitas Tim (Graph)\n";
    cout << "11. Log Aktivitas Sistem (Stack)\n";
    cout << "0. Keluar\n";
    cout << "Pilihan: ";
}

int main() {
    initSystem();
    seedData();

    int choice;
    do {
        showMainMenu();
        cin >> choice;
        switch (choice) {
            case 1:
                addTeam();
                pauseScreen();
                break;
            case 2:
                showAllTeams();
                pauseScreen();
                break;
            case 3:
                searchMenu();
                pauseScreen();
                break;
            case 4:
                deleteTeam();
                pauseScreen();
                break;
            case 5: {
                int id;
                cout << "Masukkan ID Tim: ";
                cin >> id;
                enqueueMatch(id);
                pauseScreen();
                break;
            }
            case 6:
                processMatchmaking();
                pauseScreen();
                break;
            case 7:
                showQueue();
                pauseScreen();
                break;
            case 8:
                showRankingBST();
                pauseScreen();
                break;
            case 9:
                showPlayerDirectoryAZ();
                pauseScreen();
                break;
            case 10:
                graphMenu();
                pauseScreen();
                break;
            case 11:
                showHistory();
                pauseScreen();
                break;
            case 0:
                cout << "Terima kasih. Sistem ditutup.\n";
                break;
            default:
                cout << "Pilihan tidak valid.\n";
                pauseScreen();
        }
    } while (choice != 0);

    clearBST(rankRoot);
    while (head != NULL) {
        TeamNode *trash = head;
        head = head->next;
        delete trash;
    }
    rebuildHashTable();
    return 0;
}