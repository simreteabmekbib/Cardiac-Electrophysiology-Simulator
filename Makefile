# Makefile for Cardiac Electrophysiology Simulator
# Supports MPI and OpenMP compilation

CC = gcc
CXX = g++
MPICC = mpicc
MPICXX = mpicxx

# Compiler flags
CFLAGS = -O3 -march=native -ffast-math
CPPFLAGS = -std=c++11
OMPFLAGS = -fopenmp
DEBUGFLAGS = -g -O0

# Source files
SRC = optimizedCardiac.c
# SRC = cardiac.c
OBJ = $(SRC:.c=.o)
# EXECUTABLE = cardiacsim
EXECUTABLE = optimizedCardiac

# Default target
all: $(EXECUTABLE)

# MPI + OpenMP executable
$(EXECUTABLE): $(OBJ)
	$(MPICXX) $(CFLAGS) $(CPPFLAGS) $(OMPFLAGS) -o $@ $^

# Compilation rule
%.o: %.c
	$(MPICXX) $(CFLAGS) $(CPPFLAGS) $(OMPFLAGS) -c -o $@ $<

# Debug build
debug: CFLAGS = $(DEBUGFLAGS)
debug: clean $(EXECUTABLE)

# Clean up
clean:
	rm -f $(OBJ) $(EXECUTABLE) *.o

# Help
help:
	@echo "Available targets:"
	@echo "  make           - Build optimized executable"
	@echo "  make debug     - Build with debug symbols"
	@echo "  make clean     - Remove object files and executable"
	@echo ""
	@echo "Usage examples:"
	@echo "  ./$(EXECUTABLE) -n 400 -t 100 -x 2 -y 2 -omp 4"
	@echo "  mpirun -n 4 ./$(EXECUTABLE) -n 400 -t 100 -x 2 -y 2"

.PHONY: all clean debug help