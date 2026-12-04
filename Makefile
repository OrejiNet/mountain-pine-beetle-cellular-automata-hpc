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

CC      ?= gcc
MPICC   ?= mpicc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -fopenmp
# Mientras sea esqueleto, los parámetros sin usar no son error. Quitar al implementar.
CFLAGS  += -Wno-unused-parameter
CPPFLAGS = -Iinclude
LDLIBS   = -lm

BSP_INC ?= -I/usr/local/include
BSP_LIB ?= -L/usr/local/lib -lbsponmpi

BUILD  = build
COMUN  = params grilla hexgrid rng reglas simulacion inicial io
OBJS   = $(COMUN:%=$(BUILD)/%.o)

.PHONY: all bsp test clean

all: $(BUILD)/simular $(BUILD)/test_modelo

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c include/*.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/simular: apps/simular.c $(OBJS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/test_modelo: tests/test_modelo.c $(OBJS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@ $(LDLIBS)

# --- BSP: objetos compilados con mpicc + cabeceras de BSPlib -----------------
OBJS_BSP = $(COMUN:%=$(BUILD)/bsp_%.o) $(BUILD)/bsp_bsp_sim.o

$(BUILD)/bsp_%.o: src/%.c include/*.h | $(BUILD)
	$(MPICC) $(CPPFLAGS) $(BSP_INC) $(CFLAGS) -c $< -o $@

bsp: $(BUILD)/simular_bsp

$(BUILD)/simular_bsp: apps/simular_bsp.c $(OBJS_BSP)
	$(MPICC) $(CPPFLAGS) $(BSP_INC) $(CFLAGS) $^ -o $@ $(BSP_LIB) $(LDLIBS)

test: $(BUILD)/test_modelo
	./$(BUILD)/test_modelo

clean:
	rm -rf $(BUILD)
