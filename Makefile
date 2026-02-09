# Makefile for Claims Processing System
# This simulates the "default Makefile" your manager mentioned

CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -g -I.
LIBS = -lm

# Define all object files
OBJS = main.o \
       reference_data.o \
       claim_validation.o \
       network_verification.o \
       cos_calculation.o \
       audit.o

# Target executable
TARGET = claims_system

# Default target
all: $(TARGET)

# Link all object files
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LIBS)
	@echo "Build complete: $(TARGET)"

# Compile individual source files
main.o: main.c claim.h
	$(CC) $(CFLAGS) -c main.c

reference_data.o: reference_data.c claim.h
	$(CC) $(CFLAGS) -c reference_data.c

claim_validation.o: claim_validation.c claim.h
	$(CC) $(CFLAGS) -c claim_validation.c

network_verification.o: network_verification.c claim.h
	$(CC) $(CFLAGS) -c network_verification.c

cos_calculation.o: cos_calculation.c claim.h
	$(CC) $(CFLAGS) -c cos_calculation.c

audit.o: audit.c claim.h
	$(CC) $(CFLAGS) -c audit.c

# Clean build artifacts
clean:
	rm -f $(OBJS) $(TARGET)
	@echo "Clean complete"

# Run the system
run: $(TARGET)
	./$(TARGET)

# Help target
help:
	@echo "Claims Processing System - Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  make         - Build the system"
	@echo "  make clean   - Remove build artifacts"
	@echo "  make run     - Build and run the system"
	@echo "  make help    - Show this help message"
	@echo ""
	@echo "Compiler: $(CC)"
	@echo "Flags: $(CFLAGS)"

.PHONY: all clean run help
