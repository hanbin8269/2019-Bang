# 2019-Bang
1학년떄 진행했던 C언어 프로젝트 (카드게임 "뱅!" 콘솔 구현)

## macOS / Linux 에서 실행하기

원본 `main.c` 는 Windows 전용 API(`Windows.h`, `mmsystem`, MCI)를 사용한다.
`bang_compat.h` 가 그 API들을 유닉스 터미널용(ANSI 이스케이프 + termios)으로
흉내내므로, **원본 코드는 거의 그대로** 컴파일·실행된다.

```bash
make            # 빌드 (cc/clang/gcc)
make run        # 빌드 후 실행
# 또는
./bang
```

### 원본에서 바뀐 부분 (최소)
- `main.c`: 상단의 Windows include 6줄 → `#include "bang_compat.h"` 한 줄로 교체.
  `struct Player` 정의를 프로토타입 앞으로 이동(내용 동일, clang 요구).
- 나머지(‘return;’ in main, `NULL`→정수 등 MSVC 관용 부분)는 소스 수정 없이
  컴파일 플래그로 처리 — `Makefile` 참고.
- 사운드 파일(`BANG_*.wav/mp3`)은 원작자 로컬 경로에만 있어 **무음 스텁**으로 대체.

### 실행 팁
- 화면은 190열 × 50행 콘솔 기준으로 그려진다. **터미널을 넓게** 키우고
  폰트를 작게 하면 좌석 박스가 깨지지 않는다.
- 조작: 화면 안내에 따라 숫자/글자 입력 후 Enter. "아무키나 누르십시오"는 Enter.

## 웹 버전
브라우저에서 바로 즐기는 이식판: [`index.html`](index.html) (별도 설치 없이 실행).
