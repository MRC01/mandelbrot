#include <stdio.h>
#include <unistd.h>

#include "graphics.h"

int		scr_siz[] = {GR_WIDTH, GR_HEIGHT};

bool gr_init(GrWin *g, char *winTitle)
{
	return gr_init_size(g, winTitle, GR_WIDTH, GR_HEIGHT);
}

bool gr_init_size(GrWin *g, char *winTitle, int lenx, int leny)
{
	SDL_Window		*win;
	SDL_Renderer	*ren;

	scr_siz[0] = lenx;
	scr_siz[1] = leny;

	if(SDL_Init(SDL_INIT_VIDEO))
	{
		// SDL init failed
		printSdlError("SDL_Init");
		return true;
	}
	win = SDL_CreateWindow(winTitle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, lenx, leny, 0);
	if(win)
		g->win = win;
	else
	{
		printSdlError("SDL_CreateWindow");
		return true;
	}
	ren = SDL_CreateRenderer(win, -1, 0);
	if(ren)
		g->ren = ren;
	else
	{
		printSdlError("SDL_CreateRenderer");
		return true;
	}

	// Set the default draw color to white/grey
	SDL_SetRenderDrawColor(g->ren, 200, 200, 200, SDL_ALPHA_OPAQUE);

	return false;
}

int	*gr_get_size() {
	return scr_siz;
}

void gr_clear(GrWin *g)
{
	SDL_SetRenderDrawColor(g->ren, 0, 0, 0, SDL_ALPHA_OPAQUE);
	SDL_RenderClear(g->ren);
	SDL_SetRenderDrawColor(g->ren, 200, 200, 200, SDL_ALPHA_OPAQUE);
}

void gr_show(GrWin *g)
{
	SDL_RenderPresent(g->ren);
}

void gr_setColor(GrWin *g, int c[]) {
	SDL_SetRenderDrawColor(g->ren, c[0], c[1], c[2], SDL_ALPHA_OPAQUE);
}

int gr_line(GrWin *g, double x1, double y1, double x2, double y2)
{
	return SDL_RenderDrawLineF(g->ren, x1, y1, x2, y2);
}

int gr_point(GrWin *g, double x, double y)
{
	return SDL_RenderDrawPointF(g->ren, x, y);
}

int gr_pointColor(GrWin *g, double x, double y, int c[])
{
	gr_setColor(g, c);
	return SDL_RenderDrawPointF(g->ren, x, y);
}

void gr_close(GrWin *g)
{
	SDL_DestroyRenderer(g->ren);
	SDL_DestroyWindow(g->win);
	SDL_Quit();
}

void printSdlError(char *fn)
{
		fprintf(stderr, "SDL %s failed: %s\n", fn, SDL_GetError());
}
