# makefile for media_list app
# SHELL=cmd.exe
USE_DEBUG = NO
USE_64BIT = NO
USE_UNICODE = YES
USE_CLANG = NO
USE_CYGWIN = YES

include der_libs\tool_select.mak
include der_libs\release.mak

ifeq ($(USE_DEBUG),YES)
CFLAGS = -Wall -g -c
LFLAGS = -g
else
CFLAGS = -Wall -O3 -c
LFLAGS = -s -O3
endif
CFLAGS += -Weffc++
CFLAGS += -Wno-write-strings

ifeq ($(USE_UNICODE),YES)
CFLAGS += -DUNICODE -D_UNICODE
LiFLAGS += -dUNICODE -d_UNICODE
LFLAGS += -dUNICODE -d_UNICODE
endif

ifeq ($(USE_CLANG),YES)
CFLAGS += -DUSING_CLANG
endif
LiFLAGS += -Ider_libs
CFLAGS += -Ider_libs
IFLAGS += -Ider_libs

ifeq ($(USE_STATIC),YES)
LFLAGS += -static
endif
# This is required for *some* versions of makedepend
IFLAGS += -DNOMAKEDEPEND

CPPSRC=CubicSkinManager.cpp file_handler.cpp \
der_libs/conio_min.cpp \
der_libs/common_funcs.cpp \
der_libs/common_win.cpp \
der_libs/qualify.cpp 

#LIBS=-lshlwapi -lgdi32 -lcomdlg32

OBJS = $(CPPSRC:.cpp=.o)

BASE := CubicSkinManager
BIN = $(BASE).exe

DIST_ZIP := $(BASE)V$(VERSION).zip

# Force these action-only targets to always run
.PHONY: dist

#**************************************************************************
%.o: %.cpp
	$(TOOLS)/$(GNAME) $(CFLAGS) $< -o $@

all: $(BIN)

clean:
	rm -f $(OBJS) *.exe *~ *.zip

dist:
	rm -f *.zip
	zip $(DIST_ZIP) $(BIN) Readme.md CHANGELOG.md

wc:
	wc -l $(CPPSRC)

cppc:
	cmd /C "cppcheck --project=compile_commands.json --check-level=exhaustive --enable=all --std=c++14 --suppressions-list=./.suppress.cppcheck"

check:
	cmd /C "d:\llvm\bin\clang-tidy.exe $(CPPSRC)"

clint:
	cmd /C "python ..\ClaudeLint.py --exclude der_libs"

depend: 
	makedepend $(IFLAGS) $(CPPSRC) 

$(BIN): $(OBJS)
	$(TOOLS)/$(GNAME) $(OBJS) $(LFLAGS) -o $(BIN) $(LIBS) 

# DO NOT DELETE

media_list.o: der_libs/common.h der_libs/conio_min.h media_list.h
media_list.o: der_libs/qualify.h
ext_lookup.o: der_libs/common.h der_libs/commonw.h der_libs/conio_min.h
ext_lookup.o: media_list.h file_fmts.h
file_fmts.o: der_libs/common.h der_libs/commonw.h der_libs/conio_min.h
file_fmts.o: media_list.h file_fmts.h
der_libs/conio_min.o: der_libs/common.h der_libs/conio_min.h
der_libs/common_funcs.o: der_libs/common.h
der_libs/common_win.o: der_libs/common.h der_libs/commonw.h
der_libs/qualify.o: der_libs/common.h der_libs/qualify.h
MediaInfoDll.o: MediaInfoDLL.h der_libs/common.h der_libs/commonw.h
MediaInfoDll.o: der_libs/conio_min.h media_list.h file_fmts.h
