# swisseph-zig-verify Makefile
ZIG ?= zig
UPSTREAM ?= ../swisseph
ZIGREPO ?= ../swisseph-zig
NOFMA = -g -O0 -ffp-contract=off

.PHONY: all oracles verify abi tools clean thread-safety

all: verify abi tools

oracles:
	@cd $(UPSTREAM) && for f in swedate swehouse swejpl swemmoon swemplan sweph swephlib swecl swehel; do \
	  [ -e $$f.o ] || cc $(NOFMA) -I. -c $$f.c -o $$f.o; \
	done

verify: oracles
	@./verify.sh --upstream=$(UPSTREAM) --zig=$(ZIGREPO)

abi: oracles
	@./abi-verify.sh --zig=$(ZIGREPO) --upstream=$(UPSTREAM)

tools: oracles
	@./tools_verify.sh --zig=$(ZIGREPO) --upstream=$(UPSTREAM)

thread-safety:
	@cd $(ZIGREPO) && zig test verify/concurrent/thread_safety_test.zig --dep sweph --dep swephlib --dep deltat --dep swisseph 2>&1 | tail -3

clean:
	@rm -rf corpora /tmp/verify_oracles_built /tmp/sv_*.o /tmp/tv_*
