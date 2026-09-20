/* =============================================================================
 * bang_compat.h  —  Windows 콘솔 API 호환 레이어 (macOS / Linux)
 *
 * 원본 main.c 는 Windows 전용 API(Windows.h / mmsystem / MCI)를 사용한다.
 * 이 헤더는 그 API들을 유닉스 터미널에서 동작하는 최소 구현(ANSI 이스케이프,
 * termios)으로 흉내내어, main.c 를 "거의 그대로" 컴파일/실행할 수 있게 한다.
 *
 * 사용법: main.c 상단의 Windows 관련 include 를 아래 한 줄로 교체.
 *     #include "bang_compat.h"
 *
 * 빌드: cc -std=gnu11 -o bang main.c        (추가 라이브러리 불필요)
 * 실행: ./bang        (되도록 넓은 터미널 + 작은 폰트에서 실행하세요)
 * ===========================================================================*/
#ifndef BANG_COMPAT_H
#define BANG_COMPAT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>

/* ---------- Windows 기본 타입 ---------- */
typedef unsigned long  DWORD;
typedef unsigned int   UINT;
typedef void*          LPVOID;
typedef const char*    LPCSTR;
typedef char*          LPSTR;
typedef void*          HANDLE;

/* COORD / CONSOLE_SCREEN_BUFFER_INFO (필요한 필드만) */
typedef struct { short X, Y; } COORD;
typedef struct { COORD dwCursorPosition; } CONSOLE_SCREEN_BUFFER_INFO;

/* MCI 구조체 (사용되는 필드만) */
typedef struct {
    DWORD  dwCallback;
    UINT   wDeviceID;
    LPCSTR lpstrDeviceType;
    LPCSTR lpstrElementName;
    LPCSTR lpstrAlias;
} MCI_OPEN_PARMS;

typedef struct {
    DWORD dwCallback;
    DWORD dwFrom;
    DWORD dwTo;
} MCI_PLAY_PARMS;

/* ---------- 콘솔 관련 상수 ---------- */
#define STD_OUTPUT_HANDLE      (-11)
#define STD_INPUT_HANDLE       (-10)

/* PlaySound / MCI 플래그 (값은 의미 없음, 컴파일만 되면 됨) */
#define SND_SYNC     0x0000
#define SND_ASYNC    0x0001
#define SND_NODEFAULT 0x0002
#define SND_LOOP     0x0008
#define SND_NOSTOP   0x0010
#define MCI_OPEN            0x0803
#define MCI_PLAY            0x0806
#define MCI_OPEN_ELEMENT    0x00000200L
#define MCI_OPEN_TYPE       0x00002000L
#define MCI_DGV_PLAY_REPEAT 0x00000004L

/* ---------- 내부 상태: 커서 위치 추적 ---------- */
static int g_bang_curX = 0;
static int g_bang_curY = 0;

/* Windows 콘솔 색상코드(0~15) → ANSI SGR 전경색 */
static const int g_bang_win2ansi[16] = {
    30, 34, 32, 36, 31, 35, 33, 37,   /* 0~7  : 어두운 계열 */
    90, 94, 92, 96, 91, 95, 93, 97    /* 8~15 : 밝은 계열   */
};

/* ---------- 콘솔 API 구현 ---------- */
static HANDLE GetStdHandle(int nStdHandle) { (void)nStdHandle; return (HANDLE)0; }

static void SetConsoleTextAttribute(HANDLE h, unsigned int wAttributes) {
    (void)h;
    int fg = (int)(wAttributes & 0x0F);
    printf("\033[%dm", g_bang_win2ansi[fg]);
    fflush(stdout);
}

static void SetConsoleCursorPosition(HANDLE h, COORD pos) {
    (void)h;
    g_bang_curX = pos.X;
    g_bang_curY = pos.Y;
    printf("\033[%d;%dH", pos.Y + 1, pos.X + 1);   /* ANSI 는 1-based */
    fflush(stdout);
}

static int GetConsoleScreenBufferInfo(HANDLE h, CONSOLE_SCREEN_BUFFER_INFO* info) {
    (void)h;
    if (info) {
        info->dwCursorPosition.X = (short)g_bang_curX;
        info->dwCursorPosition.Y = (short)g_bang_curY;
    }
    return 1;
}

/* ---------- Sleep (밀리초) ---------- */
static void Sleep(unsigned long ms) {
    fflush(stdout);
    usleep(ms * 1000UL);
}

/* ---------- _kbhit : 키 입력 여부(눌린 키는 소모) ---------- */
static int _kbhit(void) {
    struct termios oldt, newt;
    int oldf, ch, hit = 0;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(unsigned)(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    if (ch != EOF) hit = 1;
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    usleep(20000);   /* busy-wait 완화 */
    return hit;
}

/* ---------- 사운드/MCI : 파일이 없으므로 무음 스텁 ---------- */
static int PlaySound(const char* pszSound, void* hmod, unsigned int fdwSound) {
    (void)pszSound; (void)hmod; (void)fdwSound;
    return 1;
}
static DWORD mciSendCommand(DWORD IDDevice, UINT uMsg, DWORD fdwCommand, DWORD dwParam) {
    (void)IDDevice; (void)uMsg; (void)fdwCommand; (void)dwParam;
    return 0;
}

/* ---------- system("cls") / system("mode con ...") 처리 ---------- */
static void bang_system(const char* cmd) {
    if (!cmd) return;
    if (strncmp(cmd, "cls", 3) == 0) {
        printf("\033[2J\033[H");           /* 화면 지우고 커서 홈 */
        fflush(stdout);
    } else if (strncmp(cmd, "mode con", 8) == 0) {
        printf("\033[8;50;190t");          /* 창 크기 요청(지원 터미널만) */
        fflush(stdout);
    }
    /* 그 외 명령은 무시 */
}

/* ---------- 프로그램 시작/종료 훅 ---------- */
__attribute__((constructor))
static void bang_init(void) {
    setvbuf(stdout, NULL, _IONBF, 0);      /* 즉시 출력 */
    printf("\033[0m\033[2J\033[H");        /* 리셋 + 화면 정리 */
    fflush(stdout);
}
__attribute__((destructor))
static void bang_fini(void) {
    printf("\033[0m\n");                    /* 색상 리셋 */
    fflush(stdout);
}

/* ---------- 이름 충돌/문법 차이 해소용 매크로 (반드시 마지막) ---------- */
/* MSVC 전용 scanf_s → 표준 scanf */
#define scanf_s scanf
/* system() 을 우리 구현으로 (cls / mode con 처리) */
#define system(x) bang_system(x)
/* main.c 의 void random() 이 POSIX random(3) 와 충돌 → 이름 치환 */
#define random bang_random

#endif /* BANG_COMPAT_H */
