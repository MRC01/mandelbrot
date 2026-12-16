#include <stdbool.h>

#include <SDL2/SDL.h>

typedef struct
{
        SDL_Window      *win;
        SDL_Renderer    *ren;
} GrWin;

bool	gr_init_size(GrWin *g, char *winTitle, int lenx, int leny);

void	gr_clear(GrWin *g);
void	gr_setColor(GrWin *g, int []);
int		gr_point(GrWin *g, int x, int y),
		gr_pointColor(GrWin *g, int x, int y, int[]),
		gr_line(GrWin *g, int x1, int y1, int x2, int y2);
void	gr_show(GrWin *g);

void	gr_close(GrWin *g);

void	printSdlError(char *fn);
