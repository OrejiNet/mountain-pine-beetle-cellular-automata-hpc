# Referencias

## Paper base

- **Liu, Y. & Estep, D. (2025).** A multiscale stochastic cellular automata model for dispersion of mountain pine beetles. *Royal Society Open Science*, 12: 241934. <https://doi.org/10.1098/rsos.241934>
  - PDF: [`papers/Liu_Estep_2025_RSOS.pdf`](papers/Liu_Estep_2025_RSOS.pdf) (acceso abierto, CC BY 4.0)
  - Código: el paper lo cita como <https://github.com/Irene-liu-724/MPB-Infestation>; el repositorio está en <https://github.com/liu-yanjun-dev/MPB-Infestation> (R y Python; la calibración usa BET)
  - Tesis asociada: Liu, Y. *A Multiscale Stochastic Cellular Automaton Model for Dispersion Process with Applications to Mountain Pine Beetle Infestations*, Simon Fraser University. <https://summit.sfu.ca/_flysystem/fedora/2024-06/etd23087.pdf>
  - Imagen aérea (ScienceBase): <https://www.sciencebase.gov/catalog/item/560312d0e4b03bc34f5449aa>; usamos la versión procesada de la figura 26 del paper

## Otros autómatas celulares del escarabajo del pino

- **Bone, C. et al. (2006).** A fuzzy-constrained cellular automata model of forest insect infestations. *Ecological Modelling*, 192(1–2): 107–125. <https://doi.org/10.1016/j.ecolmodel.2005.09.013>
- **Carroll, A. et al. (2017).** MPBSpread: autómata celular espacialmente explícito para evaluar el control del escarabajo en Alberta. Informe fRI Research. <https://fidel.forestry.ubc.ca/?p=3270>
- **Marco insect-CA (2017).** Integra autómatas celulares, sensores remotos y SIG; probado con datos del escarabajo del pino. *Ecological Modelling*. <http://dx.doi.org/10.1016/j.ecolmodel.2017.03.007>
- **Brush, M. & Lewis, M. A. (2024).** Mountain pine beetle spread in forests with varying host resistance. *Ecological Modelling*, 500: 110911. <https://doi.org/10.1016/j.ecolmodel.2024.110911> (ecuaciones integro-diferenciales; sirve para comparar enfoques)

## Paralelización

- **Valiant, L. G. (1990).** A bridging model for parallel computation. *Communications of the ACM*, 33(8): 103–111. (Modelo BSP)
- Material del curso: `Modelos BSP y Map-Reduce.pdf`, `Funciones BSP-SQL.pdf`, `openmp-numba.pdf`, `Xi Cluster.pdf`.
- **Fachada, N. et al. (2017).** Parallelization strategies for spatial agent-based models. *International Journal of Parallel Programming*, 45(3): 449–481. <https://doi.org/10.1007/s10766-015-0399-9>

## Calibración

- **Butler, T., Jakeman, J. & Wildey, T. (2018).** Combining push-forward measures and Bayes' rule to construct consistent solutions to stochastic inverse problems. *SIAM J. Sci. Comput.*, 40(2): A984–A1011. <https://doi.org/10.1137/16M1087229>
- **Breidt, J., Butler, T. & Estep, D. (2011).** A measure-theoretic computational method for inverse sensitivity problems I. *SIAM J. Numer. Anal.*, 49: 1836–1859. <https://doi.org/10.1137/100785946> (citado por el paper)
- **Graham, L. et al. (2020).** BET: Butler, Estep, Tavener Method v3.0.0. <http://ut-chg.github.io/BET/>
