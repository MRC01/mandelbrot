/* This program draws a Mandelbrot set on the screen.
 * The user can input:
 *	The region in the cartesian plan to plot
 *	The number of iterations before assuming convergence
 *	The size of the graphics window to view it
 *	Whether to use shades or color
 * When the screen is drawn, the user can explore by hitting characters
 *	to move around, zoom in and out, swap shades/color, and change iteration count.
 * Code history:
 *	1985: original version in TRS-80 Extended Color Basic
 *	1987: ported to Turbo C on Leading Model D
 *	2026: ported to Linux using SDL 2.0, made interactive and multi-threaded
 */

#include <stdio.h>
#include <sys/param.h>
#include <math.h>
#include <pthread.h>

#include "graphics.h"

#define	WIN_TITLE "Mandlebrot"

#define		STARTX	-2.1
#define		STARTY	1.2
#define		HEIGHT	2.4
#define		ITERS	1024
#define		XSIZE	1200
#define		YSIZE	1000
#define		SLOW	0.05
#define		FAST	0.50
#define		THCOUNT	8

struct ThreadArgs {
	int	yStart, yEnd;
	volatile int *points;
};
typedef struct ThreadArgs ThreadArgs;

int		Sx, Sy,				// SCREEN POSITION OF PIXEL
		MaxSx, MaxSy,		// SCREEN SIZE
		iters,				// NUMBER OF ITERATIONS
		count,				// THIS ITERATION
		tCount,				// THREAD COUNT
		row, rowBlock, rowCount,
		colBlack[] = { 0, 0, 0 },
		colGreyLight[] = { 128, 128, 128 },
		colGreyDark[] = { 48, 48, 48 },
		*(*colFunc)(int);	// Pointer to function that gets color

long double aspect,				// aspect RATIO (SCREEN & WORLD)
		Wx, Wy,				// WORLD POSITION OF PIXEL
		Zx, Zy, Zx2, Zy2,	// THE WORLD POINT TO ITERATE
		height,	width,		// WORLD BOX SIZE
		temp,
		xscale, yscale,		// WORLD:SCREEN SIZE RATIO
		stx, sty, enx, eny;	// WORLD BOX BOUNDARIES

pthread_t	*worker;
ThreadArgs	*workerData;

GrWin	gr = { .win = NULL, .ren = NULL };

void dbgMsg(char *msg) {
	fprintf(stderr, "%s\n", msg);
	fflush(stderr);
}

// Given world coordinates, draw on screen
void DrawLine(GrWin *gr, long double x1, long double y1, long double x2, long double y2) {
	int		Sx1, Sy1, Sx2, Sy2;

	Sx1 = (x1 - stx) / xscale;
	Sx2 = (x2 - stx) / xscale;
	Sy1 = (y1 - sty) / yscale;
	Sy2 = (y2 - sty) / yscale;
	gr_line(gr, Sx1, Sy1, Sx2, Sy2);
}

/* Return a shade that depends on count
 * WARNING: must be thread-safe after initialization.
*/
#define SHADECOUNT	64
#define	SHADESTEP	4
int *GetShade(int count) {
	static int	init = 0,
				shades[SHADECOUNT][3];

	if(init == 0) {
		// use greyshade in steps because the gradations are hard to differentiate
		for(int i = 0; i < SHADECOUNT; i++) {
			shades[i][0] = shades[i][1] = shades[i][2] = 255 - (i * SHADESTEP);
		}
		init = 1;
	}
	return shades[count % SHADECOUNT];
}

/* Return a color that depends on count.
 * Run through ROYGBP with 4 shades of each.
 * WARNING: must be thread-safe
*/
int *GetColor(int count) {
	static int	numCols = 24,
				colors[][3] = {
				{255, 0, 0}			// red1
				, {192, 0, 0}		// red2
				, {128, 0, 0}		// red3
				, {64, 0, 0}		// red4
				, {255, 128, 0}		// orange1
				, {192, 86, 0}		// orange2
				, {128, 64, 0}		// orange3
				, {64, 32, 0}		// orange4
				, {255, 255, 0}		// yellow1
				, {192, 192, 0}		// yellow2
				, {128, 128, 0}		// yellow3
				, {64, 64, 0}		// yellow4
				, {0, 255, 0}		// green1
				, {0, 192, 0}		// green2
				, {0, 128, 0}		// green3
				, {0, 64, 0}		// green4
				, {0, 0, 255}		// blue1
				, {0, 0, 192}		// blue2
				, {0, 0, 128}		// blue3
				, {0, 0, 64}		// blue4
				, {128, 0, 255}		// purple1
				, {86, 0, 192}		// purple2
				, {64, 0, 128}		// purple3
				, {32, 0, 64}		// purple4
				};
	return colors[count % numCols];
}

/* p points to a 2-D array of colors, each of which is an int[3]
 * Copies the given color into p, at the right spot.
*/
void PackColor(volatile int *p, int x, int y, int c[]) {
	int		j;
	for(j = 0; j < 3; j++)
	 	*(p + (3 * (y * MaxSx + x)) + j) = c[j];
}

/* p points to a 2-D array of colors, each of which is an int[3]
 * Return the color at the given position in p.
*/
int *UnpackColor(volatile int *p, int x, int y) {

	return (p + (3 * (y * MaxSx + x)));
}

// The thread that computes the points
void *mbotCompute(void *args) {
	ThreadArgs	*myArgs = (ThreadArgs *)args;
	int			x, y, count;
	long double	Wx, Wy, Zx, Zy, x2, y2;
	int			*c;

	// Compute each point & set in the points buffer
	for(y = myArgs->yStart; y < myArgs->yEnd; y++) {
		for(x = 0; x < MaxSx; x++) {
			Wx = x * xscale + stx;
			Wy = y * yscale + sty;
			Zx = Zy = x2 = y2 = 0;
			count = 0;
			while(x2 + y2 < 4.0 && count < iters) {
				x2 = Zx * Zx;
				y2 = Zy * Zy;
				Zy = (Zx + Zx) * Zy + Wy;
				Zx = x2 - y2 + Wx;
				count++;
			}
			if(count == iters)
				// Converged - color black
				c = colBlack;
			else
				// Diverged - color based on iteration count
				c = (*colFunc)(count);
			PackColor(myArgs->points, x, (y - myArgs->yStart), c);
		}
	}
}

void SetDefaultParams() {
	stx = STARTX;
	sty = STARTY;
	height = HEIGHT;
	iters = ITERS;
	colFunc = GetColor;
}

void ComputeRegion() {
	width = height * aspect;
	enx = stx + width;
	eny = sty - height;
	xscale = (enx - stx) / MaxSx;
	yscale = (eny - sty) / MaxSy;
}

void PrintRegion() {
	printf("x: %Le\ny: %Le\nheight: %Le\niters: %i\n", stx, sty, height, iters);
}

void PrintHelp() {
	puts("mandelbrot {x y height xSize ySize iters threads shade}");
	puts("\tx y: the upper left coordinate (default -2.1 1.2)");
	puts("\theight: vertical coordinate range (default 2.4)");
	puts("\txSize ySize: size in pixels of display window");
	puts("\titers: iteration count before assuming convergence");
	puts("\tthreads: how many threads to use for processing");
	puts("\tshade: if specified, grey-shade instead of color");
	puts("The entire set resides within x=(-2, 1/2), y=(-1.2, 1.2).");
	puts("The width of the domain rectangle will be height*aspect ratio.");
	puts("All parameters are optional");
	puts("Commands while displayed:");
	puts("\tp: print current region parameters");
	puts("\t?: print this help screen");
	puts("\t0: set default view");
	puts("\th,j,k,l: same as Vi - left, down, up, right (shift faster)");
	puts("\tu,m: zoom out and in (shift faster)");
	puts("\ti,I: iterations: less (faster) / more (slower)");
	puts("\ts,c: shaded / colored");
}

void main(int argc, char *argv[]) {
	int		skipRedraw,
			*col, ch, i;

	if(argc==2 && argv[1][0] == '?') {
		PrintHelp();
		exit(1);
	}
	/* Set parameters to default, then override if specified
	 * We can't override screen window size or shape,
	 *	since it's created only once up front.
	*/
	MaxSx = XSIZE;
	MaxSy = YSIZE;
	tCount = THCOUNT;
	SetDefaultParams();
	if(argc > 2) {
		stx = atof(argv[1]);
		sty = atof(argv[2]);
	}
	if(argc > 3)
		height = atof(argv[3]);
	if(argc > 5) {
		MaxSx = atoi(argv[4]);
		MaxSy = atoi(argv[5]);
	}
	if(argc > 6)
		iters = atoi(argv[6]);
	if(argc > 7)
		tCount = atoi(argv[7]);
	if(argc > 8)
		colFunc = GetShade;
	aspect = (long double)MaxSx / (long double)MaxSy;

	ComputeRegion();

	// Set up the worker thread data
	worker = (pthread_t *)malloc(tCount * sizeof(pthread_t));
	workerData = (ThreadArgs *)malloc(tCount * sizeof(ThreadArgs));
	rowBlock = MaxSy / tCount;
	for(i = 0; i < tCount; i++) {
		row = rowBlock * i;
		workerData[i].yStart = row;
		if(i == tCount - 1) {
			/* The last thread goes to the end of the screen,
			 * so it has a few extra rows if screen size is not an exact multiple of thread count.
			*/
			workerData[i].yEnd = MaxSy;
		} else {
			workerData[i].yEnd = row + rowBlock;
		}

		/* Each thread computes a block of rows.
		 * Each row has MaxSx points, each of which is an int[3]
		*/
		rowCount = workerData[i].yEnd - workerData[i].yStart;
		workerData[i].points = (int *)malloc(rowCount * MaxSx * sizeof(int[3]));
	}
	// Kludge: initialize the color functions by calling them
	GetShade(0);
	GetColor(0);

	// Turn on graphics
	gr_init_size(&gr, WIN_TITLE, MaxSx, MaxSy);

	// turn off input buffering, for instant key presses
	system("/bin/stty raw -echo");
	// Re-compute & re-draw the view based on user input
	skipRedraw = ch = 0;
	while(toupper(ch) != 'Q')
	{
		if(!skipRedraw) {
			gr_clear(&gr);
			ComputeRegion();

			// Fire the threads
			for(i = 0; i < tCount; i++)
				pthread_create(&worker[i], NULL, mbotCompute, &(workerData[i]));
			// Wait for the threads to complete
			for(i = 0; i < tCount; i++)
				pthread_join(worker[i], NULL);

			// Fetch each computed point from the thread data
			for (Sy = 0; Sy < MaxSy; Sy++) {
				// Pick which thread's data to use for this row
				i = MIN(Sy / rowBlock, tCount - 1);
				for (Sx = 0; Sx < MaxSx; Sx++) {
					row = Sy - workerData[i].yStart;
					col = UnpackColor(workerData[i].points, Sx, row);
					gr_pointColor(&gr, Sx, Sy, col);
				}
			}
			// Draw X & Y axis on screen
			gr_setColor(&gr, colGreyDark);
			DrawLine(&gr, -1, sty, -1, eny);
			DrawLine(&gr, stx, 1, enx, 1);
			DrawLine(&gr, stx, -1, enx, -1);
			gr_setColor(&gr, colGreyLight);
			DrawLine(&gr, 0, sty, 0, eny);
			DrawLine(&gr, stx, 0, enx, 0);
			gr_show(&gr);
		}
		skipRedraw = 0;

		ch = getchar();
		switch(ch)
		{
		case '0': SetDefaultParams(); break;
		case 'p':
			system("/bin/stty cooked echo");
			PrintRegion();
			system("/bin/stty raw -echo");
			skipRedraw = 1;
			break;
		case '?':
			system("/bin/stty cooked echo");
			PrintHelp();
			system("/bin/stty raw -echo");
			skipRedraw = 1;
			break;
		// move left
		case 'h': stx -= SLOW * width; break;
		case 'H': stx -= FAST * width; break;
		// move right
		case 'l': stx += SLOW * width; break;
		case 'L': stx += FAST * width; break;
		// move down
		case 'j': sty -= SLOW * height; break;
		case 'J': sty -= FAST * height; break;
		// move up
		case 'k': sty += SLOW * height; break;
		case 'K': sty += FAST * height; break;
		// zoom out (move out)
		case 'u':
			stx -= width * (SLOW / 2.0);
			sty += height * (SLOW / 2.0);
			height += height * SLOW;
			break;
		case 'U':
			stx -= width * (FAST / 2.0);
			sty += height * (FAST / 2.0);
			height += height * FAST;
			break;
		// zoom in (move in)
		case 'm':
			stx += width * (SLOW / 2.0);
			sty -= height * (SLOW / 2.0);
			height -= height * SLOW;
			break;
		case 'M':
			stx += width * (FAST / 2.0);
			sty -= height * (FAST / 2.0);
			height -= height * FAST;
			break;
		// shrink/grow iterations
		case 'i': iters /= 2; break;
		case 'I': iters *= 2; break;
		// change color scheme
		case 's': colFunc = GetShade; break;
		case 'c': colFunc = GetColor; break;
		}
	}
	gr_close(&gr);
	// restore input buffering
	system("/bin/stty cooked echo");
	PrintRegion();
}
