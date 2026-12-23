#include <omp.h>
#include <stdio.h>
static volatile int x[64*64];
int main(void){ int h=omp_get_max_threads(); const int R=20000; double mejor=1e9,med[9];
 for(int k=0;k<9;k++){ double t=omp_get_wtime();
  for(int r=0;r<R;r++){
   #pragma omp parallel for schedule(static)
   for(int i=0;i<h;i++) x[i*64]++; }
  med[k]=(omp_get_wtime()-t)/R*1e6; if(med[k]<mejor) mejor=med[k]; }
 for(int i=0;i<9;i++)for(int j=i+1;j<9;j++)if(med[j]<med[i]){double q=med[i];med[i]=med[j];med[j]=q;}
 printf("%2d hebras: mediana %.2f us, min %.2f us por region\n",h,med[4],mejor); return 0; }
