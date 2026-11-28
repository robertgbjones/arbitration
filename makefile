EXE      := $(shell basename $$PWD)
CXXFLAGS := -std=c++20

.PHONY: clean

$(EXE):

clean:
	rm $(EXE)


