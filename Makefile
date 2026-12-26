USE_DEBUG = NO
USE_64BIT = NO
USE_UNICODE = NO
USE_CLANG = NO
USE_CYGWIN = YES
USE_WINMSGS = NO

include der_libs\tool_select.mak
include der_libs\release.mak

ifeq ($(USE_DEBUG),YES)
CFLAGS=-Wall -O -ggdb
LFLAGS=-mwindows 
else
CFLAGS=-Wall -O2 -c
LFLAGS=-s -mwindows 
endif
CFLAGS += -Wno-write-strings
#CFLAGS += -Wno-stringop-truncation
CFLAGS += -Weffc++

ifeq ($(USE_WINMSGS),YES)
CFLAGS += -DUSE_WINMSGS
endif

CFLAGS += -Ider_libs
IFLAGS += -Ider_libs

CSRC+=CubicSkinManager.cpp \
der_libs/common_funcs.cpp \
der_libs/common_win.cpp \
der_libs/statbar.cpp \
der_libs/winmsgs.cpp 

LIBS=-lgdi32 -lcomctl32

ifeq ($(USE_STATIC),YES)
LIBS += -static
endif

OBJS = $(CSRC:.cpp=.o) rc.o

BASE=CubicSkinManager
BINX := $(BASE).exe

DIST_ZIP := $(BASE)V$(VERSION).zip

# Force these action-only targets to always run
.PHONY: dist

#************************************************************
%.o: %.cpp
	$(TOOLS)\$(GNAME) $(CFLAGS) $< -o $@

all: $(BINX)

clean:
	rm -f *.exe $(OBJS) *.zip

dist:
	rm -f *.zip
	zip -r $(DIST_ZIP) $(BINX) *.f* readme.md LICENSE.txt CHANGELOG.md

clint:
	cmd /C "python ..\ClaudeLint.py --exclude der_libs --strip-arg=-Wno-stringop-truncation"
	
check:
	cmd /C "d:\llvm\bin\clang-tidy.exe $(CSRC)"

cppc:
	cmd /C "cppcheck --project=compile_commands.json --std=c++14 --suppressions-list=./.suppress.cppcheck"

depend:
	makedepend $(IFLAGS) $(CSRC)

#************************************************************
$(BINX): $(OBJS)
	$(TOOLS)/$(GNAME) $(OBJS) $(LFLAGS) -o $(BINX) $(LIBS) 

rc.o: $(BASE).rc 
	$(TOOLS)/$(WRNAME) $< -O coff -o $@

# DO NOT DELETE

CubicSkinManager.o: resource.h der_libs/common.h der_libs/statbar.h
