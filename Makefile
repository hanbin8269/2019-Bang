# 2019-Bang — macOS/Linux 빌드
# 원본 main.c 는 거의 그대로 두고, bang_compat.h 가 Windows 콘솔 API를 흉내낸다.
#
#   make        # 빌드
#   make run    # 빌드 후 실행 (넓은 터미널에서!)
#   make clean

CC      ?= cc
# 원본 코드가 MSVC의 관대함에 의존하는 부분(main 의 return;, NULL->정수 등)을
# 소스 수정 없이 관용 처리하기 위한 플래그.
CFLAGS  ?= -std=gnu11 -Wno-return-mismatch -Wno-int-conversion -Wno-return-type

bang: main.c bang_compat.h
	$(CC) $(CFLAGS) -o $@ main.c

run: bang
	./bang

clean:
	rm -f bang

.PHONY: run clean
