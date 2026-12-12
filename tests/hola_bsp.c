/* hola_bsp.c — comprueba que BSPonMPI funciona: cada procesador se presenta. */
#include <stdio.h>
#include <bsp.h>

static void spmd(void)
{
    bsp_begin(bsp_nprocs());
    printf("hola desde el procesador %u de %u\n", bsp_pid(), bsp_nprocs());
    bsp_end();
}

int main(int argc, char **argv)
{
    bsp_init(spmd, argc, argv);
    spmd();
    return 0;
}
