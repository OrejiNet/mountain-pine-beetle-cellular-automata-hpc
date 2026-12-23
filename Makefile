# Autómata celular del escarabajo del pino — C + OpenMP + BSPlib (BSPonMPI)
#
#   make            simulador secuencial/OpenMP y tests
#   make bsp        simulador BSP + OpenMP (requiere BSPonMPI instalado)
#   make test       corre los tests
#   make clean
#
# BSPonMPI: ajusten BSP_INC y BSP_LIB a donde quedó instalado. Si su
# instalación trae un compilador envoltorio (por ejemplo bspcc), pueden usarlo
# como BSPCC en vez de mpicc + flags.

PYTHON ?= $(shell [ -x .venv/bin/python ] && echo .venv/bin/python || echo python3)
CC       = gcc
MPICC   ?= mpicc
# BSPonMPI está escrito en C++: los ejecutables BSP se enlazan con mpicxx (como bspcc).
MPICXX  ?= mpicxx
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra
# OpenMP va aparte: no se pierde si alguien redefine CFLAGS.
CFLAGS  += -fopenmp
CPPFLAGS = -Iinclude
LDLIBS   = -lm

BSP_DIR ?= $(HOME)/opt/bsponmpi
BSP_INC  = -I$(BSP_DIR)/include
BSP_LIB  = -L$(BSP_DIR)/lib -lbsponmpi

BUILD  = build
COMUN  = params grilla hexgrid rng reglas simulacion inicial io cli patron vista
OBJS   = $(COMUN:%=$(BUILD)/%.o)

.PHONY: all bsp hola-bsp test test-bsp asan clean

all: $(BUILD)/simular $(BUILD)/calibrar $(BUILD)/test_modelo

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c include/*.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/simular: apps/simular.c $(OBJS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/calibrar: apps/calibrar.c $(OBJS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/test_modelo: tests/test_modelo.c $(OBJS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@ $(LDLIBS)

# --- BSP: objetos compilados con mpicc + cabeceras de BSPlib -----------------
OBJS_BSP = $(COMUN:%=$(BUILD)/bsp_%.o) $(BUILD)/bsp_bsp_sim.o

$(BUILD)/bsp_%.o: src/%.c include/*.h | $(BUILD)
	$(MPICC) $(CPPFLAGS) $(BSP_INC) $(CFLAGS) -c $< -o $@

bsp: $(BUILD)/simular_bsp $(BUILD)/medir_gl

$(BUILD)/medir_gl: $(BUILD)/bsp_app_medir_gl.o
	$(MPICXX) $(CFLAGS) $^ -o $@ $(BSP_LIB) $(LDLIBS)

hola-bsp: | $(BUILD)
	$(MPICC) $(BSP_INC) $(CFLAGS) -c tests/hola_bsp.c -o $(BUILD)/hola_bsp.o
	$(MPICXX) -fopenmp $(BUILD)/hola_bsp.o -o $(BUILD)/hola_bsp $(BSP_LIB) $(LDLIBS)

$(BUILD)/bsp_app_%.o: apps/%.c include/*.h | $(BUILD)
	$(MPICC) $(CPPFLAGS) $(BSP_INC) $(CFLAGS) -c $< -o $@

$(BUILD)/bsp_test_%.o: tests/%.c include/*.h | $(BUILD)
	$(MPICC) $(CPPFLAGS) $(BSP_INC) $(CFLAGS) -c $< -o $@

$(BUILD)/simular_bsp: $(BUILD)/bsp_app_simular_bsp.o $(OBJS_BSP)
	$(MPICXX) $(CFLAGS) $^ -o $@ $(BSP_LIB) $(LDLIBS)

$(BUILD)/test_bsp: $(BUILD)/bsp_test_test_bsp.o $(OBJS_BSP)
	$(MPICXX) $(CFLAGS) $^ -o $@ $(BSP_LIB) $(LDLIBS)

# Tests BSP: con 1, 2 y 3 procesadores, y en modo híbrido (2 procesos x 2 hebras).
# --mca osc ^ucx: evita avisos del componente UCX de OpenMPI, que no se usa en una sola máquina.
MPIRUN ?= mpirun --bind-to none --mca osc ^ucx
test-bsp: $(BUILD)/test_bsp $(BUILD)/simular_bsp $(BUILD)/simular
	OMP_NUM_THREADS=1 $(MPIRUN) -np 1 ./$(BUILD)/test_bsp
	OMP_NUM_THREADS=1 $(MPIRUN) -np 2 ./$(BUILD)/test_bsp
	OMP_NUM_THREADS=1 $(MPIRUN) -np 3 ./$(BUILD)/test_bsp
	OMP_NUM_THREADS=2 $(MPIRUN) -x OMP_NUM_THREADS -np 2 ./$(BUILD)/test_bsp
	MPIRUN="$(MPIRUN)" bash tests/test_evolucion.sh ./$(BUILD)

test: $(BUILD)/test_modelo $(BUILD)/simular $(BUILD)/calibrar
	./$(BUILD)/test_modelo
	./tests/test_cli.sh ./$(BUILD)/simular ./$(BUILD)/calibrar
	$(PYTHON) tests/test_calibracion.py

# Tests con AddressSanitizer/UBSan (lecturas fuera del arreglo, etc.)
ASAN_FLAGS = -std=c11 -O1 -g -Wall -Wextra -fopenmp -fsanitize=address,undefined

asan: | $(BUILD)
	$(CC) $(CPPFLAGS) $(ASAN_FLAGS) $(COMUN:%=src/%.c) tests/test_modelo.c -o $(BUILD)/test_modelo_asan $(LDLIBS)
	./$(BUILD)/test_modelo_asan

clean:
	rm -rf $(BUILD)
