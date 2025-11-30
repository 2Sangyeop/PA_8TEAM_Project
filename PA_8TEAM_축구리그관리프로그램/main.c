#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <locale.h>

// --- 파일 상수 정의 ---
#define USER_FILE "users.txt"
#define VALID_FILE "users.validation.txt"
#define TEAM_FILE "teams.txt"
#define PLAYER_FILE "players.txt"

// --- 최대 배열 크기 정의 ---
#define MAX_TEAMS 64
#define MAX_PLAYERS 300

// --- 구조체 정의 ---
typedef struct {
    char users_num[15];
    char users_id[20];
    char users_password[20];
    char users_role[20];
    char users_team[30];
} users_t;

typedef struct {
    char valid_num[15];
    char valid_role[20];
    char valid_team[30];
    char valid_status[10];
} valid_t;

typedef struct {
    char team_name[30];
    int team_points;
    int team_win;
    int team_draw;
    int team_lose;
    int team_goals_get;
    int team_goals_loss;
    int team_goal_diff;
    char recent[64];
} team_t;

typedef struct {
    char players_team[30];
    int players_number;
    char players_name[30];
    char players_captain[10];
    int players_age;
    int players_goals;
    char players_status[15];
    char players_cont_end[15];
    int players_salary;
} players_t;


// ====================================================================
// --- 1. 함수 선언 ---
// ====================================================================

//버퍼 비우기
void clear_stdin(void);
// 문자열 선, 후행 공백 제거+ 새 시작 포인터 반환
char* trim_whitespace(char* str);
int parse_csv_line(char* line, char** out, int expected);
// 팀 최근 5경기 기록 업데이트 + 오래된 기록 제거
void updateRecentRecord(char recent[], int newResult);

// 파일 존재여부 확인
void init_files_check(void);
// 팀 데이터 로드 ) teams.txt
int loadTeams(team_t arr[], int max_size);
// 팀 데이터 저장
void saveTeams(team_t arr[], int count);
// 선수 데이터 로드 ) players.txt
int loadPlayers(players_t arr[], int max_size);
// 선수 데이터 저장
void savePlayers(players_t arr[], int count);

// 권한
void sign_up(void);
int login(users_t* out);

// 리그 매니저
// 팀 순위 계산
void sortTeams(team_t teams[], int teamCount);
// 팀 순위표 출력
void displayTeams(team_t teams[], int teamCount, const users_t* u);
// 특정 팀 선수 명단 출력
void showTeamPlayers(char teamName[]);
// 특정 팀 선수 득점 정보 수정
void updatePlayerGoals(char* team, int number, int goals);
// 경기 결과 입력받아, 업데이트
void matchInput(team_t teams[], int teamCount);
// 리그 기록 수동으로 수정
void updateMatchResult(void);

// 팀 감독
// 선수 이름으로 검색 후 선수정보 출력
void searchPlayer(void);
// 현재 팀 선수의 정보 수정
void editPlayer(const users_t* current);
// 현재 팀에 새로운 선수 등록
void addPlayer(const users_t* current);
// 현재 팀 선수 방출(삭제)
void deletePlayer(const users_t* current);

//메뉴
void leagueManagerMenu(const users_t* current);
void teamManagerMenu(const users_t* current);


// ====================================================================
// --- 2. main 함수 ---
// ====================================================================

// 메인 함수
int main(void) {
    setlocale(LC_ALL, "Korean");

    // 파일 확인
    init_files_check();

    users_t current;
    int sel;

    while (1) {
        printf("\n==== K-리그 정보 관리 시스템 ====\n");
        printf("1. 회원가입\n2. 로그인\n0. 종료\n선택: ");
        if (scanf("%d", &sel) != 1) {
            clear_stdin();
            printf("[오류] 숫자를 입력해주세요.\n");
            continue;
        }
        clear_stdin();

        if (sel == 1) {
            sign_up();
        }
        else if (sel == 2) {
            if (login(&current)) {
                printf("\n[성공] 로그인 완료: %s (역할: %s, 팀: %s)\n",
                    current.users_id, current.users_role, current.users_team);

                // 로그인 직후 순위표 보여주기
                team_t teams[MAX_TEAMS];
                int teamCount = loadTeams(teams, MAX_TEAMS);
                displayTeams(teams, teamCount, &current);

                if (strcmp(current.users_role, "리그매니저") == 0) {
                    leagueManagerMenu(&current);
                }
                else if (strcmp(current.users_role, "팀감독") == 0) {
                    teamManagerMenu(&current);
                }
            }
        }
        else if (sel == 0) {
            printf("프로그램을 종료합니다.\n");
        }
        else {
            printf("[경고] 잘못된 입력입니다.\n");
        }
    }
    return 0;
}


// ====================================================================
// --- 3. 함수 정의 ---
// ====================================================================


//버퍼 비우기
void clear_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

// 문자열 선, 후행 공백 제거+ 새 시작 포인터 반환
char* trim_whitespace(char* str) {
    char* end;
    // 1. 선행 공백 제거 (포인터 이동)
    while (isspace((unsigned char)*str)) str++;
    if (*str == 0) return str;
    // 2. 후행 공백 제거 (널 문자 삽입)
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    *(end + 1) = 0;
    return str; // 새로운 시작 포인터 반환
}

int parse_csv_line(char* line, char** out, int expected) {
    int i = 0;
    if (line == NULL || *line == '\0') return 0;

    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[len - 1] = '\0';
        len--;
    }

    char* tok = strtok(line, ",");
    while (tok && i < expected) {
        out[i++] = trim_whitespace(tok);
        tok = strtok(NULL, ",");
    }
    return i;
}

// 팀 최근 5경기 기록 업데이트 + 오래된 기록 제거
void updateRecentRecord(char recent[], int newResult) {

    // 1. 추출
    unsigned char b1 = (unsigned char)(newResult >> 8);
    unsigned char b2 = (unsigned char)newResult;

    // 2. 현재 길이 계산
    size_t len = strlen(recent);

    // 3. 초기화 '-' 처리 (첫 번째 기록이 들어갈 때)
    if (len == 1 && recent[0] == '-') {
        len = 0;
    }

    // 4. 5개 기록 초과시 시프트 (5개 기록 = 10바이트)
    if (len >= 10) {
        // 가장 오래된 2바이트(1개 기록)를 제거하기 위해 2바이트 시프트
        memmove(recent, recent + 2, len - 2);
        len -= 2; // 길이 갱신 (8바이트가 됨)
    }

    // 5. 새로운 2바이트 기록 추가
    recent[len] = b1;
    recent[len + 1] = b2;
    recent[len + 2] = '\0';
}


/* -------------------- 파일 관리-------------------- */

// 파일 존재여부 확인
void init_files_check(void) {
    FILE* f = fopen(USER_FILE, "r");
    if (!f) {
        f = fopen(USER_FILE, "w");
        if (f) {
            printf("[시스템] %s 파일 생성됨.\n", USER_FILE);
            fclose(f);
        }
        else {
            fprintf(stderr, "[오류] %s 생성 불가.\n", USER_FILE);
        }
    }
    else {
        fclose(f);
    }

    const char* files[] = { TEAM_FILE, PLAYER_FILE, VALID_FILE };
    for (int i = 0; i < 3; i++) {
        f = fopen(files[i], "r");
        if (f) {
            fclose(f);
        }
        else {
            printf("[경고] %s 파일을 찾을 수 없습니다.\n", files[i]);
        }
    }
}

// 팀 데이터 로드 ) teams.txt
int loadTeams(team_t arr[], int max_size) {
    FILE* fp = fopen(TEAM_FILE, "r");
    if (!fp) return 0;

    char buffer[512];
    char temp_line[512];
    char* fields[9];
    int count = 0;

    while (fgets(buffer, sizeof(buffer), fp) && count < max_size) {
        strncpy(temp_line, buffer, sizeof(temp_line) - 1);
        temp_line[sizeof(temp_line) - 1] = '\0';

        int cnt = parse_csv_line(temp_line, fields, 9);
        if (cnt >= 8) {
            strncpy(arr[count].team_name, fields[0], 29);
            arr[count].team_name[29] = '\0';

            arr[count].team_points = atoi(fields[1]);
            arr[count].team_win = atoi(fields[2]);
            arr[count].team_draw = atoi(fields[3]);
            arr[count].team_lose = atoi(fields[4]);
            arr[count].team_goals_get = atoi(fields[5]);
            arr[count].team_goals_loss = atoi(fields[6]);
            arr[count].team_goal_diff = atoi(fields[7]);

            if (cnt >= 9) strncpy(arr[count].recent, fields[8], 63);
            else strcpy(arr[count].recent, "-");

            arr[count].recent[63] = '\0';
            count++;
        }
    }
    fclose(fp);
    return count;
}

// 팀 데이터 저장
void saveTeams(team_t arr[], int count) {
    FILE* fp = fopen(TEAM_FILE, "w");
    if (!fp) { perror("Team Save Error"); return; }
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s,%d,%d,%d,%d,%d,%d,%d,%s\n",
            arr[i].team_name, arr[i].team_points, arr[i].team_win, arr[i].team_draw,
            arr[i].team_lose, arr[i].team_goals_get, arr[i].team_goals_loss,
            arr[i].team_goal_diff, arr[i].recent);
    }
    fclose(fp);
}

// 선수 데이터 로드 ) players.txt
int loadPlayers(players_t arr[], int max_size) {
    FILE* fp = fopen(PLAYER_FILE, "r");
    if (!fp) return 0;

    char buffer[512];
    char temp_line[512];
    char* fields[9];
    int count = 0;

    while (fgets(buffer, sizeof(buffer), fp) && count < max_size) {
        strncpy(temp_line, buffer, sizeof(temp_line) - 1);
        temp_line[sizeof(temp_line) - 1] = '\0';

        int cnt = parse_csv_line(temp_line, fields, 9);
        if (cnt == 9) {
            strncpy(arr[count].players_team, fields[0], 29); arr[count].players_team[29] = '\0';
            arr[count].players_number = atoi(fields[1]);
            strncpy(arr[count].players_name, fields[2], 29); arr[count].players_name[29] = '\0';

            strncpy(arr[count].players_captain, fields[3], 9); arr[count].players_captain[9] = '\0';

            arr[count].players_age = atoi(fields[4]);
            arr[count].players_goals = atoi(fields[5]);
            strncpy(arr[count].players_status, fields[6], 14); arr[count].players_status[14] = '\0';
            strncpy(arr[count].players_cont_end, fields[7], 14); arr[count].players_cont_end[14] = '\0';
            arr[count].players_salary = atoi(fields[8]);
            count++;
        }
    }
    fclose(fp);
    return count;
}

// 선수 데이터 저장
void savePlayers(players_t arr[], int count) {
    FILE* fp = fopen(PLAYER_FILE, "w");
    if (!fp) { perror("Player Save Error"); return; }
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s,%d,%s,%s,%d,%d,%s,%s,%d\n",
            arr[i].players_team, arr[i].players_number, arr[i].players_name,
            arr[i].players_captain, arr[i].players_age, arr[i].players_goals,
            arr[i].players_status, arr[i].players_cont_end, arr[i].players_salary);
    }
    fclose(fp);
}


/* -------------------- 권한 인증 -------------------- */

// 사용자 회원가입 절차를 처리
void sign_up(void) {
    char buffer[512];
    char* fields[4];
    char reg[15];
    printf("\n[회원가입] 협회 등록번호 입력: ");
    if (scanf("%14s", reg) != 1) { clear_stdin(); return; }
    clear_stdin();

    FILE* fv = fopen(VALID_FILE, "r");
    if (!fv) { printf("[오류] %s 파일이 없습니다.\n", VALID_FILE); return; }

    int found = 0;
    valid_t v;

    while (fgets(buffer, sizeof(buffer), fv)) {
        char temp[512]; strcpy(temp, buffer);
        char* f[4];
        int cnt = parse_csv_line(temp, f, 4);
        if (cnt == 4 && strcmp(f[0], reg) == 0) {
            found = 1;
            strncpy(v.valid_num, f[0], 14); v.valid_num[14] = '\0';

            strncpy(v.valid_role, f[1], 19); v.valid_role[19] = '\0';

            strncpy(v.valid_team, f[2], 29); v.valid_team[29] = '\0';
            strncpy(v.valid_status, f[3], 9); v.valid_status[9] = '\0';
            break;
        }
    }
    fclose(fv);

    if (!found) { printf("[오류] 등록번호를 찾을 수 없습니다.\n"); return; }
    if (strcmp(v.valid_status, "Available") != 0) { printf("[오류] 이미 가입된 등록번호입니다.\n"); return; }

    users_t newu;
    strcpy(newu.users_num, v.valid_num);
    strcpy(newu.users_role, v.valid_role);
    strcpy(newu.users_team, v.valid_team);

    printf("사용할 ID 입력: ");
    if (scanf("%19s", newu.users_id) != 1) { clear_stdin(); return; }
    clear_stdin();
    printf("사용할 PW 입력: ");
    if (scanf("%19s", newu.users_password) != 1) { clear_stdin(); return; }
    clear_stdin();

    FILE* fu = fopen(USER_FILE, "r");
    if (fu) {
        char* uf[5];
        while (fgets(buffer, sizeof(buffer), fu)) {
            char t[512]; strcpy(t, buffer);
            if (parse_csv_line(t, uf, 5) == 5 && strcmp(uf[1], newu.users_id) == 0) {
                printf("[오류] 이미 존재하는 ID입니다.\n");
                fclose(fu); return;
            }
        }
        fclose(fu);
    }

    fu = fopen(USER_FILE, "a");
    if (!fu) return;
    fprintf(fu, "%s,%s,%s,%s,%s\n", newu.users_num, newu.users_id, newu.users_password, newu.users_role, newu.users_team);
    fclose(fu);

    fv = fopen(VALID_FILE, "r");
    FILE* ftmp = fopen("temp_valid.txt", "w");
    if (!fv || !ftmp) { if (fv) fclose(fv); if (ftmp) fclose(ftmp); return; }

    while (fgets(buffer, sizeof(buffer), fv)) {
        char t[512]; strcpy(t, buffer);
        char* f[4];
        if (parse_csv_line(t, f, 4) == 4) {
            if (strcmp(f[0], newu.users_num) == 0) {
                // 새로운 파일에 "Used"로 업데이트
                fprintf(ftmp, "%s,%s,%s,Used\n", f[0], f[1], f[2]);
            }
            else {
                // 나머지 줄은 그대로 
                fprintf(ftmp, "%s,%s,%s,%s\n", f[0], f[1], f[2], f[3]);
            }
        }
    }
    fclose(fv); fclose(ftmp);
    remove(VALID_FILE);
    rename("temp_valid.txt", VALID_FILE);

    printf("[성공] 가입 완료! (팀: %s)\n", newu.users_team);
}

// 사용자 로그인 절차를 처리하고 성공 시 사용자 정보를 반환
int login(users_t* out) {
    char id[20], pw[20];
    printf("\n[로그인] ID: "); scanf("%19s", id); clear_stdin();
    printf("[로그인] PW: "); scanf("%19s", pw); clear_stdin();

    FILE* f = fopen(USER_FILE, "r");
    if (!f) { printf("[오류] 회원 정보 파일이 없습니다.\n"); return 0; }

    char buffer[512];
    char* fields[5];
    while (fgets(buffer, sizeof(buffer), f)) {
        char t[512]; strcpy(t, buffer);
        if (parse_csv_line(t, fields, 5) == 5) {
            if (strcmp(fields[1], id) == 0 && strcmp(fields[2], pw) == 0) {
                strcpy(out->users_num, fields[0]);
                strcpy(out->users_id, fields[1]);
                strcpy(out->users_password, fields[2]);
                strcpy(out->users_role, fields[3]);
                strcpy(out->users_team, fields[4]);
                fclose(f);
                return 1;
            }
        }
    }
    fclose(f);
    printf("[실패] ID 또는 PW를 확인하세요.\n");
    return 0;
}


// 팀 순위를 계산 기준(승점, 득실차, 다득점)에 따라 정렬
void sortTeams(team_t teams[], int teamCount) {
    for (int i = 0; i < teamCount - 1; i++) {
        for (int j = i + 1; j < teamCount; j++) {
            int swap = 0;
            if (teams[j].team_points > teams[i].team_points) swap = 1;
            else if (teams[j].team_points == teams[i].team_points) {
                if (teams[j].team_goal_diff > teams[i].team_goal_diff) swap = 1;
                else if (teams[j].team_goal_diff == teams[i].team_goal_diff) {
                    if (teams[j].team_goals_get > teams[i].team_goals_get) swap = 1;
                }
            }
            if (swap) {
                team_t temp = teams[i];
                teams[i] = teams[j];
                teams[j] = temp;
            }
        }
    }
}

// 팀 순위표 출력
void displayTeams(team_t teams[], int teamCount, const users_t* u) {
    sortTeams(teams, teamCount);
    printf("\n================================================\n");
    printf("               K-리그 순위표\n");
    printf("================================================\n");
    printf("순위 | 팀명      | 승점 | 경기 | W-D-L | 득실차 | 최근5경기\n");
    printf("------------------------------------------------\n");
    for (int i = 0; i < teamCount; i++) {
        printf("%2d    | %-8s | %4d | %4d | %2d-%2d-%2d | %5d | %s\n",
            i + 1, teams[i].team_name, teams[i].team_points,
            teams[i].team_win + teams[i].team_draw + teams[i].team_lose,
            teams[i].team_win, teams[i].team_draw, teams[i].team_lose,
            teams[i].team_goal_diff, teams[i].recent);
    }
    printf("------------------------------------------------\n");
}

// 특정 팀 선수 명단 출력
void showTeamPlayers(char teamName[]) {
    players_t p[MAX_PLAYERS];
    int cnt = loadPlayers(p, MAX_PLAYERS);
    int found = 0;

    char safeName[30];
    strcpy(safeName, teamName);
    char* trimmedName = trim_whitespace(safeName);

    printf("\n===== [%s] 선수 명단 =====\n", trimmedName);
    // [수정] 주급 항목을 포함하도록 헤더 수정 및 폭 재조정 (이름, 상태 열 확장)
    printf("No | 이름          | 나이 | 골 | 상태      | 계약만료 | 주급\n");
    printf("----------------------------------------------------------------\n"); // 폭 조정
    for (int i = 0; i < cnt; i++) {
        if (strcmp(p[i].players_team, trimmedName) == 0) {
            found = 1;
            // players_salary 출력 추가 및 필드 폭 조정 (이름: -12s, 상태: -8s로 확장)
            printf("%2d | %-12s | %3d | %2d | %-8s | %-10s | %5d\n",
                p[i].players_number, p[i].players_name, p[i].players_age,
                p[i].players_goals, p[i].players_status, p[i].players_cont_end,
                p[i].players_salary);
        }
    }
    if (!found) printf("해당 팀의 선수가 없거나 팀 이름을 잘못 입력했습니다.\n");
    printf("----------------------------------------------------------------\n"); // 폭 조정
}

// 특정 팀 선수 득점 정보 수정
void updatePlayerGoals(char* team, int number, int goals) {
    players_t p[MAX_PLAYERS];
    int cnt = loadPlayers(p, MAX_PLAYERS);
    int updated = 0;

    char safeTeam[30];
    strcpy(safeTeam, team);
    char* trimmedTeam = trim_whitespace(safeTeam);

    for (int i = 0; i < cnt; i++) {
        if (strcmp(p[i].players_team, trimmedTeam) == 0 && p[i].players_number == number) {
            p[i].players_goals += goals;
            updated = 1;
            printf("  [%s] %s 선수 득점 추가 완료 (총 %d골)\n", trimmedTeam, p[i].players_name, p[i].players_goals);
            break;
        }
    }
    if (updated) savePlayers(p, cnt);
    else printf("  [경고] %s 팀 등번호 %d번 선수를 찾을 수 없습니다.\n", trimmedTeam, number);
}

// 경기 결과 입력받아, 업데이트
void matchInput(team_t teams[], int teamCount) {
    char tA[30], tB[30];
    int sA, sB;
    int idxA = -1, idxB = -1;

    printf("\n[경기 결과 등록]\n");
    printf("홈팀 이름: "); scanf("%29s", tA); clear_stdin();
    printf("원정팀 이름: "); scanf("%29s", tB); clear_stdin();

    char* teamAName = trim_whitespace(tA);
    char* teamBName = trim_whitespace(tB);

    for (int i = 0; i < teamCount; i++) {
        if (strcmp(teams[i].team_name, teamAName) == 0) idxA = i;
        if (strcmp(teams[i].team_name, teamBName) == 0) idxB = i;
    }

    if (idxA == -1 || idxB == -1) { printf("[오류] 팀을 찾을 수 없습니다.\n"); return; }

    printf("%s 득점: ", teamAName); scanf("%d", &sA); clear_stdin();
    printf("%s 득점: ", teamBName); scanf("%d", &sB); clear_stdin();

    teams[idxA].team_goals_get += sA; teams[idxA].team_goals_loss += sB;
    teams[idxB].team_goals_get += sB; teams[idxB].team_goals_loss += sA;
    teams[idxA].team_goal_diff = teams[idxA].team_goals_get - teams[idxA].team_goals_loss;
    teams[idxB].team_goal_diff = teams[idxB].team_goals_get - teams[idxB].team_goals_loss;

    int resA, resB;
    if (sA > sB) {
        teams[idxA].team_win++; teams[idxA].team_points += 3;
        teams[idxB].team_lose++;
        resA = '승'; resB = '패';
    }
    else if (sA < sB) {
        teams[idxB].team_win++; teams[idxB].team_points += 3;
        teams[idxA].team_lose++;
        resA = '패'; resB = '승';
    }
    else {
        teams[idxA].team_draw++; teams[idxA].team_points += 1;
        teams[idxB].team_draw++; teams[idxB].team_points += 1;
        resA = '무'; resB = '무';
    }

    updateRecentRecord(teams[idxA].recent, resA);
    updateRecentRecord(teams[idxB].recent, resB);

    int pNum;
    if (sA > 0) printf("\n[%s 득점 선수 입력]\n", teamAName);
    for (int i = 0; i < sA; i++) {
        printf("%d번째 골 넣은 선수 등번호: ", i + 1);
        scanf("%d", &pNum); clear_stdin();
        updatePlayerGoals(teamAName, pNum, 1);
    }
    if (sB > 0) printf("\n[%s 득점 선수 입력]\n", teamBName);
    for (int i = 0; i < sB; i++) {
        printf("%d번째 골 넣은 선수 등번호: ", i + 1);
        scanf("%d", &pNum); clear_stdin();
        updatePlayerGoals(teamBName, pNum, 1);
    }

    saveTeams(teams, teamCount);
    printf("\n[성공] 경기 결과 저장 완료.\n");
}

// 리그 기록 수동으로 수정
void updateMatchResult(void) {
    team_t teams[MAX_TEAMS];
    int cnt = loadTeams(teams, MAX_TEAMS);
    char name[30];

    printf("\n[경기 기록 수정(팀 스탯)]\n팀 이름: ");
    scanf("%29s", name); clear_stdin();

    char* trimmedName = trim_whitespace(name);

    int idx = -1;
    for (int i = 0; i < cnt; i++) if (strcmp(teams[i].team_name, trimmedName) == 0) idx = i;

    if (idx == -1) { printf("[오류] 팀 없음\n"); return; }

    printf("현재: 승점 %d, 득실 %d, 최근 %s\n", teams[idx].team_points, teams[idx].team_goal_diff, teams[idx].recent);

    int score, lose;
    printf("추가/수정할 득점: "); scanf("%d", &score);
    printf("추가/수정할 실점: "); scanf("%d", &lose);

    teams[idx].team_goals_get += score;
    teams[idx].team_goals_loss += lose;
    teams[idx].team_goal_diff = teams[idx].team_goals_get - teams[idx].team_goals_loss;

    printf("결과 (1:승 2:무 3:패): ");
    int res; scanf("%d", &res); clear_stdin();

    int rChar = 0;
    if (res == 1) { teams[idx].team_win++; teams[idx].team_points += 3; rChar = '승'; }
    else if (res == 2) { teams[idx].team_draw++; teams[idx].team_points += 1; rChar = '무'; }
    else if (res == 3) { teams[idx].team_lose++; rChar = '패'; }

    if (rChar) updateRecentRecord(teams[idx].recent, rChar);

    saveTeams(teams, cnt);
    printf("[성공] 수정 완료.\n");
}

// 선수 이름으로 검색 후 선수정보 출력
void searchPlayer(void) {
    players_t p[MAX_PLAYERS];
    int cnt = loadPlayers(p, MAX_PLAYERS);
    char name[30];

    printf("\n[선수 검색] 이름: ");
    scanf("%29s", name); clear_stdin();

    char* trimmedName = trim_whitespace(name);

    int found = 0;
    for (int i = 0; i < cnt; i++) {
        if (strcmp(p[i].players_name, trimmedName) == 0) {
            found = 1;
            printf(">> [%s] %s (No.%d), %d세, %d골, %s\n",
                p[i].players_team, p[i].players_name, p[i].players_number,
                p[i].players_age, p[i].players_goals, p[i].players_status);
        }
    }
    if (!found) printf("[알림] 선수를 찾을 수 없습니다.\n");
}

// 현재 팀 선수의 정보 수정
void editPlayer(const users_t* current) {
    players_t p[MAX_PLAYERS];
    int cnt = loadPlayers(p, MAX_PLAYERS);
    char name[30];

    printf("\n[선수 수정] 이름: ");
    scanf("%29s", name); clear_stdin();
    char* trimmedName = trim_whitespace(name);

    int idx = -1;
    // 선수 이름과 현재 감독의 팀 이름이 모두 일치하는 선수를 찾는다
    for (int i = 0; i < cnt; i++) {
        if (strcmp(p[i].players_name, trimmedName) == 0 && strcmp(p[i].players_team, current->users_team) == 0) {
            idx = i;
            break; // 해당 팀의 선수를 찾았으므로 즉시 종료
        }
    }

    if (idx == -1) {
        printf("[오류] 해당 선수(%s)는 내 팀(%s)에 없습니다. 이름 확인 필요.\n", trimmedName, current->users_team);
        return;
    }


    printf("1.등번호 2.상태 3.계약일 4.주급\n선택: ");
    int sel; scanf("%d", &sel); clear_stdin();

    printf("변경할 값 입력: ");
    switch (sel) {
    case 1:
        printf("현재 등번호: %d -> ", p[idx].players_number);
        scanf("%d", &p[idx].players_number); break;
    case 2:
        printf("현재 상태: %s -> ", p[idx].players_status);
        scanf("%14s", p[idx].players_status); break;
    case 3:
        printf("현재 계약일: %s -> ", p[idx].players_cont_end);
        scanf("%14s", p[idx].players_cont_end); break;
    case 4:
        printf("현재 주급: %d -> ", p[idx].players_salary);
        scanf("%d", &p[idx].players_salary); break;
    default: printf("잘못된 선택\n"); return;
    }
    savePlayers(p, cnt);
    printf("[성공] 수정 완료\n");
}

// 현재 팀에 새로운 선수 등록
void addPlayer(const users_t* current) {
    FILE* fp = fopen(PLAYER_FILE, "a");
    if (!fp) return;

    players_t p;
    strcpy(p.players_team, current->users_team);

    printf("\n[선수 등록 - %s]\n", p.players_team);
    printf("이름: "); scanf("%29s", p.players_name);
    printf("등번호: "); scanf("%d", &p.players_number);
    printf("주장(Y/N): "); scanf("%s", p.players_captain);
    printf("나이: "); scanf("%d", &p.players_age);
    printf("골 수: "); scanf("%d", &p.players_goals);
    printf("상태: "); scanf("%14s", p.players_status);
    printf("계약종료일: "); scanf("%14s", p.players_cont_end);
    printf("주급: "); scanf("%d", &p.players_salary);
    clear_stdin();

    fprintf(fp, "%s,%d,%s,%s,%d,%d,%s,%s,%d\n",
        p.players_team, p.players_number, p.players_name, p.players_captain,
        p.players_age, p.players_goals, p.players_status, p.players_cont_end, p.players_salary);

    fclose(fp);
    printf("[성공] 등록 완료\n");
}

// 현재 팀 선수 방출(삭제)
void deletePlayer(const users_t* current) {
    players_t p[MAX_PLAYERS];
    int cnt = loadPlayers(p, MAX_PLAYERS);
    char name[30];

    printf("\n[선수 방출] 이름: ");
    scanf("%29s", name); clear_stdin();
    char* trimmedName = trim_whitespace(name);

    int idx = -1;
    // 선수 이름과 현재 감독의 팀 이름이 모두 일치하는 선수를 찾는다
    for (int i = 0; i < cnt; i++) {
        if (strcmp(p[i].players_name, trimmedName) == 0 && strcmp(p[i].players_team, current->users_team) == 0) {
            idx = i;
            break; // 해당 팀의 선수를 찾았으므로 즉시 종료
        }
    }

    if (idx == -1) {
        printf("[오류] 해당 선수(%s)는 내 팀(%s)에 없습니다. 이름 확인 필요.\n", trimmedName, current->users_team);
        return;
    }

    FILE* fp = fopen(PLAYER_FILE, "w");
    if (!fp) return;
    for (int i = 0; i < cnt; i++) {
        if (i == idx) continue;
        fprintf(fp, "%s,%d,%s,%s,%d,%d,%s,%s,%d\n",
            p[i].players_team, p[i].players_number, p[i].players_name,
            p[i].players_captain, p[i].players_age, p[i].players_goals,
            p[i].players_status, p[i].players_cont_end, p[i].players_salary);
    }
    fclose(fp);
    printf("[성공] 방출(삭제) 완료: %s\n", p[idx].players_name);
}

/* -------------------- 메뉴 -------------------- */
// 리그 매니저 메뉴를 제공
void leagueManagerMenu(const users_t* current) {
    int sel;
    team_t teams[MAX_TEAMS];
    while (1) {
        printf("\n[리그 매니저] 1.순위표 2.선수조회 3.경기등록 4.기록수정 0.로그아웃: ");
        if (scanf("%d", &sel) != 1) { clear_stdin(); continue; }
        clear_stdin();
        if (sel == 1) displayTeams(teams, loadTeams(teams, MAX_TEAMS), current);
        else if (sel == 2) {
            char tName[30]; printf("팀 이름: "); scanf("%29s", tName); clear_stdin();
            showTeamPlayers(tName);
        }
        else if (sel == 3) matchInput(teams, loadTeams(teams, MAX_TEAMS));
        else if (sel == 4) updateMatchResult();
        else if (sel == 0) break;
    }
}

// 팀 감독 메뉴를 제공
void teamManagerMenu(const users_t* current) {
    int sel;
    team_t teams[MAX_TEAMS];
    while (1) {
        printf("\n[%s 감독] 1.순위표 2.내팀선수 3.선수검색 4.수정 5.등록 6.방출 0.로그아웃: ", current->users_team);
        if (scanf("%d", &sel) != 1) { clear_stdin(); continue; }
        clear_stdin();
        if (sel == 1) displayTeams(teams, loadTeams(teams, MAX_TEAMS), current);
        else if (sel == 2) showTeamPlayers(current->users_team);
        else if (sel == 3) searchPlayer();
        else if (sel == 4) editPlayer(current);
        else if (sel == 5) addPlayer(current);
        else if (sel == 6) deletePlayer(current);
        else if (sel == 0) break;
    }
}