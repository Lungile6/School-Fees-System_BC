# School Fees Blockchain — build with OpenSSL (SHA-256). Link with -lcrypto.
CC = cc
CFLAGS = -Wall -Wextra -I.
LDFLAGS = -lcrypto -lm

OBJS = main.o blockchain.o sha256_impl.o validation.o
TARGET = school_fees_bc

# Sanitizers (AddressSanitizer + UBSan + LeakSanitizer) — macOS-friendly alternative to valgrind
SANITIZE_CFLAGS = -g -fsanitize=address,undefined
SANITIZE_LDFLAGS = -fsanitize=address,undefined

.PHONY: all clean sanitize

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

# Build for memory/leak checking (run with: ./school_fees_bc or ASAN_OPTIONS=detect_leaks=1 ./school_fees_bc)
sanitize: CFLAGS += $(SANITIZE_CFLAGS)
sanitize: LDFLAGS += $(SANITIZE_LDFLAGS)
sanitize: clean $(TARGET)

main.o: main.c blockchain.h validation.h
	$(CC) $(CFLAGS) -c main.c

blockchain.o: blockchain.c blockchain.h sha256_impl.h
	$(CC) $(CFLAGS) -c blockchain.c

sha256_impl.o: sha256_impl.c sha256_impl.h
	$(CC) $(CFLAGS) -c sha256_impl.c

validation.o: validation.c validation.h
	$(CC) $(CFLAGS) -c validation.c

clean:
	rm -f $(OBJS) $(TARGET) blockchain.dat

# On macOS, valgrind is often unavailable. Use: make sanitize && ./school_fees_bc
# Leak report at exit: ASAN_OPTIONS=detect_leaks=1 ./school_fees_bc
