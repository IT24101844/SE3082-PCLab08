MPICC ?= mpicc
MPICXX ?= mpicxx
CFLAGS ?= -O2 -Wall -Wextra -std=c11
CXXFLAGS ?= -O2 -Wall -Wextra -std=c++11

PROGRAMS = hello_mpi messages1 message2 sum_mpi pi_mpi message_mismatch \
           message2_bsend pi_any_source pi_bsend

.PHONY: all clean
all: $(addprefix build/,$(PROGRAMS))

build:
	mkdir -p build

build/hello_mpi: hello_mpi.c | build
	$(MPICC) $(CFLAGS) $< -o $@

build/sum_mpi: sum_mpi.c | build
	$(MPICC) $(CFLAGS) $< -o $@

build/pi_mpi: pi_mpi.c | build
	$(MPICC) $(CFLAGS) $< -o $@

build/pi_any_source: pi_mpi.c | build
	$(MPICC) $(CFLAGS) -DANY_SOURCE $< -o $@

build/pi_bsend: pi_mpi.c | build
	$(MPICC) $(CFLAGS) -DANY_SOURCE -DBUFFERED_SEND $< -o $@

build/messages1: messages1.cc | build
	$(MPICXX) $(CXXFLAGS) $< -o $@

build/message_mismatch: messages1.cc | build
	$(MPICXX) $(CXXFLAGS) -DMISMATCH $< -o $@

build/message2: message2.cc | build
	$(MPICXX) $(CXXFLAGS) $< -o $@

build/message2_bsend: message2.cc | build
	$(MPICXX) $(CXXFLAGS) -DBUFFERED_SEND $< -o $@

clean:
	rm -rf build
