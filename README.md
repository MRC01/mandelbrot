# mandelbrot
Draw the mandelbrot set and enable exploration

History

I first wrote this in 1985 on a TRS-80 in Extended Color Basic.
In 1987 when I got Turbo C, I wrote this for my Leading Edge Model D
(a 4.77 MHz IBM PC clone).
In Dec 2026, nearly 40 years later, I dusted off the code
and ported it to run on Linux using SDL 2.0.

Get the code, go to the directory and type "make".

Type "mandelbrot" to run it.

Type "mandelbrot ?" to get a help screen.

Note on Threading

The most obvious performance upgrade is multi-threading.
Every point is computed individually, so they can all run simultaneously
and independently, with no coordination.
This is sometimes called [Embarrassingly Parallel](https://en.wikipedia.org/wiki/Embarrassingly_parallel).
If you have N cores, with N threads it runs N times as fast.
The default thread count is 8, though this can be set by parameter.
The main thread gives each of the N threads 1/N of the scan lines.
Each thread computes its scan lines and stores the results in a buffer.
The main thread launches the threads, waits for them to complete,
then scans the buffers and draws the screen.

Another threading tradeoff: each thread processes its block of scan lines and stores the results in its buffer.
But what results should it store: the raw value (an int), or the color to use (an int[3])?
The first takes only 1/3 as much storage space, and it enables switching between color & shade views without reprocessing, but only redrawing.
The second is more efficient because it performs the raw value to color lookup on each thread, thus in parallel,
while the first does it on the main thread, which is single-threaded and slower.
