# Makefile — Tarea 2 SO (Lectores/Escritores), C++17 / Linux.
# Responsable: Integrante 1.

CXX      ?= g++
CXXSTD   := -std=c++17
WARN     := -Wall -Wextra
INC      := -Iinclude
CXXFLAGS := $(CXXSTD) -O2 $(WARN) $(INC) -pthread

# Fuentes reutilizables (sin main()). Los tests enlazan estas.
LIB_SRCS := src/monitor_rw.cpp src/control_atomico_rw.cpp src/verificador.cpp
MAIN_SRC := src/rw.cpp
SRCS     := $(MAIN_SRC) $(LIB_SRCS)
HDRS     := $(wildcard include/*.hpp)

# Cada tests/test_*.cpp es un binario independiente con su propio main().
# No enlazan rw.cpp: deben definir `thread_local int id_hebra = -1;`.
TEST_SRCS := $(wildcard tests/test_*.cpp)
TEST_BINS := $(TEST_SRCS:.cpp=)

SAN_FLAGS_BASE := $(CXXSTD) -g -O1 $(WARN) $(INC) -pthread

.PHONY: all tsan asan test clean

all: rw

rw: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@

tsan: rw_tsan
rw_tsan: $(SRCS) $(HDRS)
	$(CXX) $(SAN_FLAGS_BASE) -fsanitize=thread $(SRCS) -o $@

asan: rw_asan
rw_asan: $(SRCS) $(HDRS)
	$(CXX) $(SAN_FLAGS_BASE) -fsanitize=address,undefined $(SRCS) -o $@

tests/test_%: tests/test_%.cpp $(LIB_SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $< $(LIB_SRCS) -o $@

test: $(TEST_BINS)
	@if [ -z "$(TEST_BINS)" ]; then \
		echo "No hay tests en tests/ (tests/test_*.cpp)"; \
	else \
		fallos=0; \
		for t in $(TEST_BINS); do \
			echo "== $$t"; \
			./$$t || fallos=$$((fallos+1)); \
		done; \
		if [ $$fallos -ne 0 ]; then echo "Tests fallidos: $$fallos"; exit 1; fi; \
		echo "Todos los tests pasaron."; \
	fi

clean:
	rm -f rw rw_tsan rw_asan $(TEST_BINS)
