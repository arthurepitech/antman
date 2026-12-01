##
## EPITECH PROJECT, 2023
## antman
## File description:
## Builds antman and giantman, runs the tests, builds the web demo
##

ROOT		=	.
include build.mk

ANTMAN		=	antman/antman
GIANTMAN	=	giantman/giantman
UNIT_TESTS	=	unit_tests
SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all -g
# Fake stacks make the small per pixel functions 60 times slower; the fuzz
# targets keep that check.
SANITIZE_RUN	=	ASAN_OPTIONS=detect_stack_use_after_return=0
# Criterion's headers are not pedantic C11 clean, and tests compare enums.
TEST_FLAGS	=	-Wno-pedantic -Wno-conversion -Wno-sign-conversion
DAMAGED		=	tests/fixtures/samples/*
FUZZ_TIME	?=	60

all:
	$(MAKE) -C antman
	$(MAKE) -C giantman

$(UNIT_TESTS): $(LIB_SRC) $(wildcard tests/unit/*.c) $(HEADERS) tests/unit/helpers.h
	$(CC) $(CFLAGS) $(INCLUDES) $(CPPFLAGS) $(TEST_FLAGS) --coverage -o $@ \
		$(filter %.c,$^) $(LDFLAGS) -lcriterion

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

cli: all
	sh tests/cli/run_cli.sh ./$(ANTMAN) ./$(GIANTMAN)

robustness:
	$(CC) $(CFLAGS) $(INCLUDES) $(CPPFLAGS) $(SANITIZE) -o robustness_tests \
		$(LIB_SRC) tests/robustness/robustness.c $(LDFLAGS)
	$(SANITIZE_RUN) ./robustness_tests $(DAMAGED)

property:
	$(CC) $(CFLAGS) $(INCLUDES) $(CPPFLAGS) $(SANITIZE) -o property_tests \
		$(LIB_SRC) tests/property/property.c $(LDFLAGS)
	$(SANITIZE_RUN) ./property_tests

tests_run: unit cli robustness property

# Fails when a Makefile rule misbehaves or a delivered binary imports a
# function the subject does not authorize; writes functions.json for the web
# demo. Built in the pinned Debian image CI uses: needs Docker on x86-64.
check-functions:
	sh ci/check_in_debian.sh functions.json

# libFuzzer needs LLVM clang (Apple's has none): make fuzz CC=clang
fuzz: all
	mkdir -p fuzz_corpus
	for f in tests/fixtures/samples/*; do \
		case $$f in *.ppm) t=3 ;; *) t=1 ;; esac; \
		./$(ANTMAN) $$f $$t > fuzz_corpus/$${f##*/}.ant; \
	done
	$(CC) $(INCLUDES) $(CPPFLAGS) -g -O1 -fsanitize=fuzzer,address,undefined \
		-o fuzz_giantman $(LIB_SRC) tests/fuzz/fuzz_giantman.c
	$(CC) $(INCLUDES) $(CPPFLAGS) -g -O1 -fsanitize=fuzzer,address,undefined \
		-o fuzz_round_trip $(LIB_SRC) tests/fuzz/fuzz_round_trip.c
	./fuzz_giantman -max_total_time=$(FUZZ_TIME) -max_len=65536 fuzz_corpus
	./fuzz_round_trip -max_total_time=$(FUZZ_TIME) -max_len=4096

bench: all
	sh tests/bench/ratios.sh ./$(ANTMAN) ./$(GIANTMAN)

web:
	$(MAKE) -C web

clean:
	rm -f *.gcda *.gcno property_failure.bin crash-* leak-* timeout-*
	rm -rf fuzz_corpus

fclean: clean
	$(MAKE) -C antman fclean
	$(MAKE) -C giantman fclean
	rm -f $(UNIT_TESTS) robustness_tests property_tests functions.json
	rm -f fuzz_giantman fuzz_round_trip

re: fclean all

.PHONY: all unit cli robustness property tests_run check-functions fuzz \
	bench web clean fclean re
