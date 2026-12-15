#include <stdbool.h>

#include <SDL2/SDL.h>

#define	GR_WIDTH 1600
#define	GR_HEIGHT 1000

typedef struct
{
        SDL_Window      *win;
        SDL_Renderer    *ren;
} GrWin;

bool	gr_init(GrWin *g, char *winTitle);
bool	gr_init_size(GrWin *g, char *winTitle, int lenx, int leny);
int		*gr_get_size();

void	gr_clear(GrWin *g);
void	gr_setColor(GrWin *g, int []);
int		gr_point(GrWin *g, double x, double y),
		gr_pointColor(GrWin *g, double x, double y, int[]);
int		gr_line(GrWin *g, double x1, double y1, double x2, double y2);
void	gr_show(GrWin *g);

void	gr_close(GrWin *g);

void	printSdlError(char *fn);
